# graphics-fiasco

A Dhaka Metro Rail passenger taps his card, goes through the gate and walks to the platform.
Made with C++, OpenGL and GLUT.

![Demo](docs/demo.gif)

**Start here: [WALKTHROUGH.md](WALKTHROUGH.md)** explains how to run it on Windows or Linux, what each
stage shows, where everything is in the code, and how to present it.

## Quick start (Linux)

```bash
g++ card_punching_entry.cpp -o card_punching_entry -lglut -lGLU -lGL
./card_punching_entry
```

## Plotted graph

`metro_graph.c` makes the GeoGebra graph the scene is based on:

```bash
gcc -O2 -Wall metro_graph.c -o metro_graph
./metro_graph
```

![Graph](metro_graph.png)

## Project report

[Project report (Word)](docs/Metro_Scene4_Project_Report.docx): names, student IDs and contributions are left blank.

## BanglishBERT-M Experimental Branch

This branch is reserved for BanglishBERT-M experiments and comparisons.
