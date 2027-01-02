#include "../../src/zhamba/engine/Document.hpp"
#include "random.hpp"
#include "test.hpp"
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <new>
#include <memory>
#include <thread>

using namespace zhamba;

// Counts what a thread allocates while it says that it mustn't. The thread sanitizer has its own operators, so not with that.
#if defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define THREAD_SANITIZER
#endif
#endif
static thread_local bool noAllocations = false;
static std::atomic<int> allocations{0};
#ifndef THREAD_SANITIZER
static void* allocate(std::size_t n) {
	if (noAllocations)
		allocations++;
	if (void* p = std::malloc(n ? n : 1))
		return p;
	throw std::bad_alloc();
}
void* operator new(std::size_t n) { return allocate(n); }
void* operator new[](std::size_t n) { return allocate(n); }
void operator delete(void* p) noexcept {
	if (noAllocations)
		allocations++;
	std::free(p);
}
void operator delete[](void* p) noexcept { operator delete(p); }
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { operator delete(p); }
#endif

TEST(threads_editing_while_it_plays) {
	std::unique_ptr<Player> player(new Player);
	std::unique_ptr<Document> doc(new Document);
	player->setSampleRate(48000.f);
	doc->load(randomSong(2));
	doc->sync(*player);
	allocations = 0;
	std::atomic<bool> done{false};
	std::atomic<long> samples{0};
	std::atomic<bool> sane{true};

	std::thread audio([&] {
		noAllocations = true;
		Inputs in;
		Random r(77);
		while (!done.load(std::memory_order_relaxed)) {
			for (float& v : in.in)
				v = r(100) * .1f;
			in.reset = r(200) ? 0.f : 10.f;
			for (int i = 0; i < 64; i++) {
				player->process(in);
				if (!(std::fabs(player->out(i % 8, i % 8)) <= 10.f))
					sane = false;
			}
			samples += 64;
		}
		noAllocations = false;
	});

	Random r(11);
	std::vector<Edit> history;
	doc->onEdit = [&](const Edit& e, bool) { history.push_back(e); };
	const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(3);
	long frames = 0, seen = 0, notes = 0;
	while (std::chrono::steady_clock::now() < end) {
		switch (r(12)) {
			case 0: player->send(Message::PLAY, r(3), r(8), r(4), r(8), r(12)); break;
			case 1: player->send(Message::MUTE, r(256)); break;
			case 2: player->send(Message::PREVIEW, r(8), r(120), r(128)); break;
			case 3: player->send(Message::PREVIEW_OFF, r(8)); break;
			case 4: player->send(Message::ARM, r(9) - 1); break;
			case 5:
				if (!history.empty()) {
					doc->apply(history.back(), false);
					history.pop_back();
				}
				break;
			case 6: {
				const Song other = randomSong((uint32_t) r(1000));
				doc->replace(other);
				doc->finish();
				break;
			}
			default:
				for (int k = 0; k < 30; k++) {
					const int o = Song::step(r(12), r(kSteps));
					doc->set(o, (uint8_t) r(kNotes));
				}
				doc->finish();
		}
		doc->sync(*player);
		const View& v = player->view();
		seen += v.playing;
		StepShown s;
		Recorded n;
		LaneRow l;
		while (player->nextStep(s))
			CHECK(s.track < kTracks && s.row < kSteps);
		while (player->nextRecorded(n)) {
			doc->write(n);
			notes++;
		}
		while (player->nextLane(l))
			;
		frames++;
		std::this_thread::sleep_for(std::chrono::microseconds(200));
	}
	done = true;
	audio.join();
	CHECK_EQ(allocations.load(), 0); // the audio thread never touched the heap
	CHECK(sane.load());
	CHECK(samples.load() > 10000);
	CHECK(frames > 100);
	CHECK(seen > 0);
	CHECK(notes > 0);
}

TEST(threads_the_audio_side_never_sees_half_a_song) {
	// every byte of a song is the same number here, so half of one would show
	std::unique_ptr<Latest<Song>> songs(new Latest<Song>);
	std::unique_ptr<Song> first(new Song);
	for (int i = 0; i < 3; i++) {
		std::memset(songs->writing().b, 0, Song::SIZE);
		songs->publish();
		songs->read();
	}
	std::atomic<bool> done{false};
	std::atomic<int> torn{0}, changes{0};
	std::thread reader([&] {
		int last = 0;
		while (!done) {
			const Song& s = songs->read();
			const int v = s.b[0];
			for (int i = 0; i < Song::SIZE; i += 97)
				if (s.b[i] != v)
					torn++;
			if (v != last)
				changes++;
			last = v;
		}
	});
	const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(1);
	for (int n = 1; std::chrono::steady_clock::now() < end; n++) {
		std::memset(songs->writing().b, n & 255, Song::SIZE);
		songs->publish();
	}
	done = true;
	reader.join();
	CHECK_EQ(torn.load(), 0);
	CHECK(changes.load() > 10);
}

TEST(player_plays_the_edit_that_was_made_just_before) {
	std::unique_ptr<Player> p(new Player);
	Document d;
	p->setSampleRate(48000.f);
	d.set(Song::step(5, 0), kMiddleC + 12);
	d.set(Song::step(5, 0) + 2, 4);
	d.sync(*p);
	p->send(Message::PLAY, PLAY_PHRASE, 0, 0, 0, 5);
	p->process(Inputs());
	CHECK_NEAR(p->out(4, CH_PITCH), 1., 1e-5);
	CHECK_NEAR(p->out(4, CH_GATE), 10., 0.);
	const View& v = p->view();
	CHECK(v.playing);
	CHECK_EQ((int) v.tracks[0].phrase, 5);
	CHECK_NEAR(v.voices[4].out[CH_PITCH], 1., 1e-5);
	d.set(Song::step(5, 0) + 2, kInstruments - 1); // the last one gets there as well
	d.sync(*p);
	p->send(Message::PLAY, PLAY_PHRASE, 0, 0, 0, 5);
	for (int i = 0; i < 2000; i++)
		p->process(Inputs());
	CHECK_NEAR(p->out(kInstruments - 1, CH_GATE), 10., 0.);
	CHECK_NEAR(p->view().voices[kInstruments - 1].out[CH_PITCH], 1., 1e-5);
}
