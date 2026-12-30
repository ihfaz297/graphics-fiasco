# graphics-fiasco

A metro station ticket gate scene drawn as a point-to-point graph.
`metro_graph.c` generates the GeoGebra file, with no extra libraries needed.

![Metro graph](metro_graph.png)

## Build and run

```bash
gcc -O2 -Wall metro_graph.c -o metro_graph
./metro_graph
```

This creates:

- `metro_graph.ggb`: open it in the [GeoGebra Graphing Calculator](https://www.geogebra.org/graphing)
- `metro_graph.txt`: every point, and the order to join them

To change the drawing, edit the functions called by `drawScene()` and run it again.
