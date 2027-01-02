# Building the plugin

Requirements: the [Rack 2 SDK](https://vcvrack.com/downloads), and the compiler and tools listed in VCV's [plugin development tutorial](https://vcvrack.com/manual/PluginDevelopmentTutorial).

Unpack the SDK next to this folder, or pass its path:

```
make RACK_DIR=/path/to/Rack-SDK
make install RACK_DIR=/path/to/Rack-SDK
```

Close Rack before `make install`. It copies the plugin into Rack's user folder.

The plugin compiles for Windows, Linux, and Macs with Intel and Apple processors. It has been tested in Rack on Apple silicon only.

## Tests

The sequencer, the editor, the sampler and the screen drawing are plain C++11 without Rack's headers. Their tests need only a compiler:

```
make -C tests
make -C tests/zhamba
make -C tests/antioch ONLY=loop
make -C tests SAN=address,undefined
make -C tests SAN=thread
```

The first line tests all modules, and the second only Zhamba. `ONLY` runs the tests with that word in their name. `SAN` builds them with sanitizers.

The GitHub workflow runs the tests and builds the plugin for all four systems. It is started by hand from the Actions page.

## The panels

The panels' pictures are rendered in Blender. Each module has a folder for it, `art/zhamba` and `art/antioch`, with the same files:

- `layout.js` has all positions: jacks, keys, knobs, displays, and the text on the displays.
- `scene.py` models the panel and renders it.
- `panel.py` generates the lettering, the renders, the pictures in `res` and the headers in the module's `ui` folder.

`panel.py` takes about two minutes and requires Node, Chrome, Blender 5 and Python with Pillow:

```
python3 art/zhamba/panel.py
python3 art/zhamba/panel.py --draft
```

`--draft` renders a rough version into `build/art` and changes nothing else.

The generated files are in the repository. Building the plugin doesn't require this step.
