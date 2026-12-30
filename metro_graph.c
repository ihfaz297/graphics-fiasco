#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_POINTS 600
#define MAX_SEGMENTS 600
#define NAME_LENGTH 48

#define ZIP_LOCAL_HEADER 0x04034b50
#define ZIP_CENTRAL_HEADER 0x02014b50
#define ZIP_END_RECORD 0x06054b50
#define ZIP_VERSION 20
#define ZIP_DATE 0x21
#define CRC_POLYNOMIAL 0xedb88320UL

typedef struct {
    double x;
    double y;
} Point;

typedef struct {
    int start;
    int end;
} Segment;

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} TextBuffer;

static Point points[MAX_POINTS];
static Segment segments[MAX_SEGMENTS];
static int pointCount;
static int segmentCount;
static int circleCount;
static int showLabels = 1;

static TextBuffer xml;
static TextBuffer joiningOrder;

static void stopWithError(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(1);
}

static void append(TextBuffer *buffer, const char *format, ...) {
    va_list arguments;

    va_start(arguments, format);
    int added = vsnprintf(NULL, 0, format, arguments);
    va_end(arguments);
    if (added < 0) stopWithError("Could not format text");

    size_t needed = buffer->length + added + 1;
    if (needed > buffer->capacity) {
        char *biggerData = realloc(buffer->data, needed * 2);
        if (biggerData == NULL) stopWithError("Out of memory");
        buffer->data = biggerData;
        buffer->capacity = needed * 2;
    }

    va_start(arguments, format);
    vsnprintf(buffer->data + buffer->length, added + 1, format, arguments);
    va_end(arguments);
    buffer->length += added;
}

static void getPointName(int index, char *name) {
    char letter = 'A' + index % 26;
    int round = index / 26;

    if (round == 0) snprintf(name, NAME_LENGTH, "%c", letter);
    else snprintf(name, NAME_LENGTH, "%c%d", letter, round);
}

static void getGeogebraName(int index, char *name) {
    char letter = 'A' + index % 26;
    int round = index / 26;

    if (round == 0) snprintf(name, NAME_LENGTH, "%c", letter);
    else snprintf(name, NAME_LENGTH, "%c_{%d}", letter, round);
}

static void writePointXml(int index) {
    char name[NAME_LENGTH];
    getGeogebraName(index, name);

    append(&xml, "<expression label=\"%s\" exp=\"(%g, %g)\" type=\"point\"/>\n",
           name, points[index].x, points[index].y);
    append(&xml, "<element type=\"point\" label=\"%s\">", name);
    append(&xml, "<show object=\"true\" label=\"%s\"/>", showLabels ? "true" : "false");
    append(&xml, "<objColor r=\"21\" g=\"101\" b=\"192\" alpha=\"0\"/>");
    append(&xml, "<layer val=\"1\"/><labelMode val=\"0\"/>");
    append(&xml, "<pointSize val=\"3\"/><pointStyle val=\"0\"/></element>\n");
}

static void writeLineStyleXml(void) {
    append(&xml, "<show object=\"true\" label=\"false\"/>");
    append(&xml, "<objColor r=\"60\" g=\"60\" b=\"60\" alpha=\"0\"/><layer val=\"0\"/>");
    append(&xml, "<lineStyle thickness=\"4\" type=\"0\" typeHidden=\"1\" opacity=\"255\"/>");
    append(&xml, "</element>\n");
}

static void writeSegmentXml(int number, int start, int end) {
    char a[NAME_LENGTH], b[NAME_LENGTH];
    getGeogebraName(start, a);
    getGeogebraName(end, b);

    append(&xml, "<command name=\"CurveCartesian\">");
    append(&xml, "<input a0=\"x(%s) + t (x(%s) - x(%s))\"", a, b, a);
    append(&xml, " a1=\"y(%s) + t (y(%s) - y(%s))\"", a, b, a);
    append(&xml, " a2=\"t\" a3=\"0\" a4=\"1\"/>");
    append(&xml, "<output a0=\"s_{%d}\"/></command>\n", number);
    append(&xml, "<element type=\"curvecartesian\" label=\"s_{%d}\">", number);
    writeLineStyleXml();
}

static int findOrAddPoint(double x, double y) {
    for (int i = 0; i < pointCount; i++) {
        if (points[i].x == x && points[i].y == y) return i;
    }
    if (pointCount == MAX_POINTS) stopWithError("Too many points");

    points[pointCount].x = x;
    points[pointCount].y = y;
    writePointXml(pointCount);
    pointCount++;
    return pointCount - 1;
}

static int segmentExists(int a, int b) {
    for (int i = 0; i < segmentCount; i++) {
        if (segments[i].start == a && segments[i].end == b) return 1;
        if (segments[i].start == b && segments[i].end == a) return 1;
    }
    return 0;
}

static void joinPoints(int start, int end) {
    if (segmentExists(start, end)) return;
    if (segmentCount == MAX_SEGMENTS) stopWithError("Too many segments");

    segments[segmentCount].start = start;
    segments[segmentCount].end = end;
    segmentCount++;
    writeSegmentXml(segmentCount, start, end);
}

static void drawLines(const char *title, int closed, int count, const Point *corners) {
    if (count < 2) stopWithError("A shape needs at least two points");

    char name[NAME_LENGTH];
    int first = findOrAddPoint(corners[0].x, corners[0].y);
    int previous = first;

    getPointName(first, name);
    append(&joiningOrder, "%-28s %s", title, name);

    for (int i = 1; i < count; i++) {
        int current = findOrAddPoint(corners[i].x, corners[i].y);
        joinPoints(previous, current);
        getPointName(current, name);
        append(&joiningOrder, " - %s", name);
        previous = current;
    }

    if (closed) {
        joinPoints(previous, first);
        getPointName(first, name);
        append(&joiningOrder, " - %s", name);
    }
    append(&joiningOrder, "\n");
}

#define COUNT(corners) ((int)(sizeof(corners) / sizeof((corners)[0])))

#define drawShape(title, ...)                             \
    do {                                                  \
        Point corners[] = {__VA_ARGS__};                  \
        drawLines(title, 1, COUNT(corners), corners);     \
    } while (0)

#define drawPath(title, ...)                              \
    do {                                                  \
        Point corners[] = {__VA_ARGS__};                  \
        drawLines(title, 0, COUNT(corners), corners);     \
    } while (0)

static void drawBox(const char *title, double left, double bottom, double right, double top) {
    drawShape(title, {left, bottom}, {right, bottom}, {right, top}, {left, top});
}

static void drawCircle(const char *title, double x, double y, double radius) {
    if (radius <= 0) stopWithError("A circle needs a positive radius");

    circleCount++;
    append(&xml, "<expression label=\"k_{%d}\" ", circleCount);
    append(&xml, "exp=\"k_{%d}: (x - %g)^2 + (y - %g)^2 = %g^2\" type=\"conic\"/>\n",
           circleCount, x, y, radius);
    append(&xml, "<element type=\"conic\" label=\"k_{%d}\">", circleCount);
    writeLineStyleXml();
    append(&joiningOrder, "%-28s circle, centre (%g, %g), radius %g\n", title, x, y, radius);
}

static const char *partTitle(const char *owner, const char *part) {
    static char title[NAME_LENGTH];
    snprintf(title, sizeof title, "%s %s", owner, part);
    return title;
}

static void drawGate(const char *gate, double x, int hasCardReader) {
    drawBox(partTitle(gate, "front"), x, 0, x + 8, 16);
    drawShape(partTitle(gate, "roof"), {x, 16}, {x + 8, 16}, {x + 15, 20}, {x + 7, 20});
    drawPath(partTitle(gate, "side"), {x + 15, 20}, {x + 15, 0}, {x + 8, 0});

    if (hasCardReader) {
        drawBox(partTitle(gate, "card reader"), x + 2, 12, x + 6, 14);
    }
    drawShape(partTitle(gate, "arrow"),
              {x + 4, 10}, {x + 7, 7}, {x + 5, 7}, {x + 5, 2},
              {x + 3, 2}, {x + 3, 7}, {x + 1, 7});
}

static void drawMan(const char *man, double x, double footY, double hipY) {
    double shoulderY = hipY + 9;
    double handY = hipY + 1;

    drawBox(partTitle(man, "shirt"), x - 2.5, hipY, x + 2.5, shoulderY);
    drawCircle(partTitle(man, "head"), x, shoulderY + 2.5, 2.5);
    drawPath(partTitle(man, "left arm"), {x - 2.5, shoulderY}, {x - 4, handY});
    drawPath(partTitle(man, "right arm"), {x + 2.5, shoulderY}, {x + 4, handY});
    drawPath(partTitle(man, "left leg"), {x - 1.5, hipY}, {x - 1.5, footY});
    drawPath(partTitle(man, "right leg"), {x + 1.5, hipY}, {x + 1.5, footY});
}

static void drawCeiling(void) {
    drawPath("Ceiling edge 1", {0, 60}, {20, 46}, {29, 46});
    drawPath("Ceiling edge 2", {34, 46}, {54, 46});
    drawPath("Ceiling edge 3", {59, 46}, {71, 46});
    drawPath("Ceiling edge 4", {76, 46}, {84, 46}, {100, 60});
    drawShape("Ceiling light 1", {18, 58}, {24, 58}, {25, 55}, {20, 55});
    drawShape("Ceiling light 2", {84, 58}, {90, 58}, {88, 55}, {83, 55});
}

static void drawEntryText(void) {
    showLabels = 0;
    drawPath("Letter E", {60, 55}, {57, 55}, {57, 52}, {60, 52});
    drawPath("Letter E bar", {57, 53.5}, {59, 53.5});
    drawPath("Letter N", {61, 52}, {61, 55}, {64, 52}, {64, 55});
    drawPath("Letter T top", {65, 55}, {68, 55});
    drawPath("Letter T stem", {66.5, 55}, {66.5, 52});
    drawPath("Letter R", {69, 52}, {69, 55}, {72, 55}, {72, 53.5}, {69, 53.5});
    drawPath("Letter R leg", {70.5, 53.5}, {72, 52});
    drawPath("Letter Y arms", {73, 55}, {74.5, 53.5}, {76, 55});
    drawPath("Letter Y stem", {74.5, 53.5}, {74.5, 52});
    showLabels = 1;
}

static void drawEntrySign(void) {
    drawBox("Sign board", 44, 50, 80, 57);
    drawPath("Sign hanger 1", {48, 60}, {48, 57});
    drawPath("Sign hanger 2", {76, 60}, {76, 57});
    drawShape("Sign arrow",
              {51, 56}, {54, 53}, {52, 53}, {52, 51},
              {50, 51}, {50, 53}, {48, 53});
    drawEntryText();
}

static void drawWindows(void) {
    drawBox("Window 1", 2, 38, 10, 48);
    drawPath("Window 1 bar", {6, 38}, {6, 48});
    drawBox("Window 2", 91, 40, 99, 50);
    drawPath("Window 2 bar", {95, 40}, {95, 50});
}

static void drawPlant(void) {
    drawShape("Plant pot", {4, 20}, {7, 20}, {8, 24}, {3, 24});
    drawShape("Plant leaves",
              {5.5, 24}, {1, 27}, {4, 28}, {3, 33},
              {5.5, 30}, {8, 33}, {7, 28}, {10, 27});
}

static void drawGates(void) {
    drawBox("Left gate front", 1, 0, 6, 16);
    drawShape("Left gate roof", {1, 16}, {6, 16}, {13, 20}, {8, 20});
    drawPath("Left gate side", {13, 20}, {13, 0}, {6, 0});
    drawGate("Gate 1", 32, 1);
    drawGate("Gate 2", 54, 1);
    drawGate("Gate 3", 76, 0);
    drawBox("Barrier upper rail", 69, 15, 76, 17);
    drawBox("Barrier lower rail", 69, 6, 76, 8);
}

static void drawWoman(void) {
    drawShape("Woman dress", {48, 11}, {53, 11}, {52, 27}, {49, 27});
    drawCircle("Woman head", 50.5, 29.5, 2.5);
    drawPath("Woman left leg", {49.5, 11}, {49.5, 6});
    drawPath("Woman right leg", {51.5, 11}, {51.5, 6});
    drawPath("Woman left arm", {49, 27}, {47.5, 18});
    drawPath("Woman right arm", {52, 27}, {53.5, 18});
}

static void drawPassenger(void) {
    drawCircle("Passenger head", 20, 34, 5);
    drawPath("Passenger hair", {15, 34}, {20, 36}, {24, 37});
    drawPath("Passenger shoulders", {16, 23}, {15, 26}, {18, 29}, {22, 29}, {26, 26});
    drawPath("Passenger arm",
             {26, 26}, {30, 19}, {36, 14}, {35, 12},
             {28, 15}, {25, 20}, {24, 24});
    drawPath("Passenger shirt", {25, 20}, {25, 5}, {16, 5}, {16, 8});
    drawPath("Passenger left leg", {16, 5}, {16, 0});
    drawPath("Passenger right leg", {25, 5}, {25, 0});
    drawPath("Passenger leg gap", {20, 0}, {20.5, 3}, {21, 0});
}

static void drawBackpack(void) {
    drawShape("Backpack",
              {16, 8}, {20, 8}, {22, 10}, {22, 20},
              {20, 23}, {16, 23}, {14, 20}, {14, 10});
    drawBox("Backpack pocket", 16, 10, 20, 15);
    drawPath("Backpack strap 1", {17, 23}, {18, 29});
    drawPath("Backpack strap 2", {20, 23}, {22, 29});
}

static void drawScene(void) {
    drawBox("Border", 0, 0, 100, 60);
    drawCeiling();
    drawBox("Column 1", 29, 24, 34, 60);
    drawEntrySign();
    drawBox("Column 2", 54, 24, 59, 50);
    drawBox("Column 3", 71, 24, 76, 50);
    drawWindows();
    drawPlant();
    drawGates();
    drawMan("Man 1", 43, 20, 24);
    drawMan("Man 2", 65, 20, 24);
    drawMan("Man 3", 87, 20, 24);
    drawMan("Man 4", 95.5, 4, 14);
    drawWoman();
    drawPassenger();
    drawBackpack();
}

static void writeXmlHeader(void) {
    append(&xml, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
    append(&xml, "<geogebra format=\"5.0\" version=\"5.0.600.0\" app=\"graphing\" platform=\"w\">\n");
    append(&xml, "<euclidianView><viewNumber viewNo=\"1\"/><size width=\"1100\" height=\"660\"/>");
    append(&xml, "<coordSystem xZero=\"40\" yZero=\"620\" scale=\"10\" yscale=\"10\"/>");
    append(&xml, "<evSettings axes=\"true\" grid=\"true\" gridIsBold=\"false\" pointCapturing=\"3\"");
    append(&xml, " rightAngleStyle=\"1\" checkboxSize=\"26\" gridType=\"3\"/>");
    append(&xml, "<bgColor r=\"255\" g=\"255\" b=\"255\"/><axesColor r=\"0\" g=\"0\" b=\"0\"/>");
    append(&xml, "<gridColor r=\"192\" g=\"192\" b=\"192\"/>");
    for (int axis = 0; axis < 2; axis++) {
        append(&xml, "<axis id=\"%d\" show=\"true\" label=\"\" unitLabel=\"\"", axis);
        append(&xml, " tickStyle=\"1\" showNumbers=\"true\"/>");
    }
    append(&xml, "</euclidianView>\n");
    append(&xml, "<kernel><continuous val=\"false\"/><decimals val=\"2\"/>");
    append(&xml, "<angleUnit val=\"degree\"/><coordStyle val=\"0\"/></kernel>\n");
    append(&xml, "<construction title=\"Card Punching and Entry\" author=\"\" date=\"\">\n");
}

static void writeXmlFooter(void) {
    append(&xml, "</construction>\n</geogebra>\n");
}

static unsigned long calculateCrc(const char *data, size_t length) {
    unsigned long crc = 0xffffffffUL;

    for (size_t i = 0; i < length; i++) {
        crc ^= (unsigned char)data[i];
        for (int bit = 0; bit < 8; bit++) {
            if (crc & 1) crc = (crc >> 1) ^ CRC_POLYNOMIAL;
            else crc = crc >> 1;
        }
    }
    return crc ^ 0xffffffffUL;
}

static void writeNumber(FILE *file, unsigned long value, int byteCount) {
    for (int i = 0; i < byteCount; i++) {
        fputc(value & 255, file);
        value >>= 8;
    }
}

static void writeZeros(FILE *file, int byteCount) {
    for (int i = 0; i < byteCount; i++) fputc(0, file);
}

static void writeZipFileDetails(FILE *file, unsigned long crc, const char *fileName) {
    writeZeros(file, 6);
    writeNumber(file, ZIP_DATE, 2);
    writeNumber(file, crc, 4);
    writeNumber(file, xml.length, 4);
    writeNumber(file, xml.length, 4);
    writeNumber(file, strlen(fileName), 2);
}

static int closeSafely(FILE *file, const char *path) {
    int writeFailed = ferror(file);
    int closeFailed = fclose(file) != 0;

    if (writeFailed || closeFailed) {
        fprintf(stderr, "Could not finish writing %s\n", path);
        remove(path);
        return 0;
    }
    return 1;
}

static int saveGeogebraFile(const char *path) {
    const char *innerFile = "geogebra.xml";
    unsigned long crc = calculateCrc(xml.data, xml.length);
    FILE *file = fopen(path, "wb");

    if (file == NULL) {
        perror(path);
        return 0;
    }

    writeNumber(file, ZIP_LOCAL_HEADER, 4);
    writeNumber(file, ZIP_VERSION, 2);
    writeZipFileDetails(file, crc, innerFile);
    writeZeros(file, 2);
    fputs(innerFile, file);
    fwrite(xml.data, 1, xml.length, file);

    long directoryStart = ftell(file);
    writeNumber(file, ZIP_CENTRAL_HEADER, 4);
    writeNumber(file, ZIP_VERSION, 2);
    writeNumber(file, ZIP_VERSION, 2);
    writeZipFileDetails(file, crc, innerFile);
    writeZeros(file, 16);
    fputs(innerFile, file);

    long directoryEnd = ftell(file);
    writeNumber(file, ZIP_END_RECORD, 4);
    writeZeros(file, 4);
    writeNumber(file, 1, 2);
    writeNumber(file, 1, 2);
    writeNumber(file, directoryEnd - directoryStart, 4);
    writeNumber(file, directoryStart, 4);
    writeZeros(file, 2);

    return closeSafely(file, path);
}

static int savePointList(const char *path) {
    FILE *file = fopen(path, "w");

    if (file == NULL) {
        perror(path);
        return 0;
    }

    fprintf(file, "POINTS\n");
    for (int i = 0; i < pointCount; i++) {
        char name[NAME_LENGTH], entry[2 * NAME_LENGTH];
        int endOfRow = i % 5 == 4 || i == pointCount - 1;

        getPointName(i, name);
        snprintf(entry, sizeof entry, "%s (%g, %g)", name, points[i].x, points[i].y);
        fprintf(file, "%-18s%s", entry, endOfRow ? "\n" : "");
    }

    fprintf(file, "\nSHAPES (join the points in this order)\n%s", joiningOrder.data);
    return closeSafely(file, path);
}

static void freeBuffers(void) {
    free(xml.data);
    free(joiningOrder.data);
}

int main(void) {
    writeXmlHeader();
    drawScene();
    writeXmlFooter();

    int pointListSaved = savePointList("metro_graph.txt");
    int geogebraFileSaved = saveGeogebraFile("metro_graph.ggb");
    freeBuffers();

    if (!pointListSaved || !geogebraFileSaved) return 1;

    printf("%d points, %d segments, %d circles\n", pointCount, segmentCount, circleCount);
    return 0;
}
