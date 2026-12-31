# Building Zhamba

You need the [Rack 2 SDK](https://vcvrack.com/downloads) for your system, and the compiler and tools listed for it in VCV's [plugin development tutorial](https://vcvrack.com/manual/PluginDevelopmentTutorial).

Unpack the SDK next to this folder, or pass its path:

```
make RACK_DIR=/path/to/Rack-SDK
make install RACK_DIR=/path/to/Rack-SDK
```

Close Rack before `make install`. It copies the plugin into Rack's user folder.

The plugin compiles for Windows, Linux, and Macs with Intel and Apple processors. So far it has only been used in Rack on a Mac with Apple silicon, so reports from the others are welcome.

## Tests

The sequencer, the editor and the screen drawing are plain C++11 without Rack's headers. Their tests need a compiler and nothing else:

```
make -C tests
make -C tests ONLY=clock
make -C tests SAN=address,undefined
make -C tests SAN=thread
```

`ONLY` runs the tests with that word in their name. `SAN` builds them with sanitizers.

The GitHub workflow runs the tests and builds the plugin for all four systems. It only runs when someone starts it from the Actions page.

## The panels

The panel pictures are rendered in Blender from `art/scene.py`. All positions come from `art/layout.js`: jacks, keys, knobs, displays, and the text on the displays. Change a position there and nowhere else.

This makes the lettering, the renders, the pictures in `res/` and the headers in `src/ui/`. It takes about two minutes and needs Node, Chrome, Blender 5 and Python with Pillow:

```
python3 art/panel.py
python3 art/panel.py --draft
```

`--draft` makes a quick, rough render in `build/art` and leaves everything else alone.

The results are in the repository, so you don't need any of this to build the plugin.
