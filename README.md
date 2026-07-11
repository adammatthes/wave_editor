# Wave Editor

## Description
This is a simple wave editor that allows you to manipulate the shape of a sound wave and save to .wav

## Required Installations

```bash
sudo apt update
sudo apt install libsdl2-dev build-essential
```

## Compiling

```bash
./build.sh
```

## Running

```bash
./synth
```

## Using the Editor

The grey buttons are presets to give you a starting shape for your wave. These include SINE, SQR, SPIK, and FLAT.

In the wave section, you can perform editing with left-clicks or right-clicks.

With left mouse, you can directly drag a section of the wave you have selected.

With right mouse, you can drag to highlight a portion of the wave; then left click one of the purple buttons. SPIK will apply spike shapes to the highlighted sections. HARD will apply square shapes to the highlighted section. Depending on where on the purple button you click, you can make the size of the spikes or squares bigger or smaller. Higher up on the button: bigger shapes. Lower on the button: smaller shapes.

The green button (PLAY) will play your wave sound. You can continue to edit the wave while it is playing to hear the changes in real time. STOP will stop the sound.

The up and down arrows can be used to change the frequency of the wave. Up raises; down lowers.

To save the current wave, press 's' on the keyboard. You should see a message indicating the .wav was successfully created.
