#ifdef _WIN32
#include <windows.h>
#endif

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>

const float WORLD_WIDTH = 100.0f;
const float WORLD_HEIGHT = 60.0f;
const float PI = 3.14159265f;

const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 720;
const int FRAME_DELAY = 16;
const float LONGEST_FRAME_SECONDS = 0.05f;

const float MAN_CENTER_X = 20.0f;
const float MAN_FEET_Y = -12.0f;
const float HORIZON_Y = 36.0f;

const float APPROACH_START_X = -8.0f;
const float APPROACH_START_Y = 1.0f;
const float GATE_LANE_X = 25.5f;
const float GATE_DOOR_Y = 4.0f;
const float GATE_CLEARED_Y = 7.0f;
const float DOORWAY_X = 25.5f;
const float DOORWAY_Y = 24.0f;
const float PLATFORM_EXIT_X = 34.0f;

const float APPROACH_SECONDS = 5.0f;
const float STOP_SECONDS = 0.7f;
const float ARM_RAISE_SECONDS = 1.4f;
const float CARD_HOLD_SECONDS = 1.2f;
const float ARM_LOWER_SECONDS = 1.0f;
const float GATE_MOVE_SECONDS = 1.3f;
const float RESTART_DELAY_SECONDS = 2.0f;
const float WALKING_SPEED = 6.5f;
const float STEPS_PER_UNIT = 0.42f;

enum AnimationState {
    APPROACHING,
    STOPPING,
    CARD_PUNCHING,
    CARD_VALIDATED,
    GATE_OPENING,
    ENTERING,
    GATE_CLOSING,
    MOVING_TO_PLATFORM,
    WAITING_TO_RESTART
};

AnimationState currentState = APPROACHING;
float stateSeconds = 0.0f;
int previousFrameTime = 0;

float manX = APPROACH_START_X;
float manY = APPROACH_START_Y;
float walkCycle = 0.0f;
float walkStrength = 1.0f;
float armRaise = 0.0f;
float turnAway = 0.0f;
float gateOpening = 0.0f;
bool cardAccepted = false;
bool manVisible = true;

float limitToUnitRange(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

float blendValues(float start, float end, float amount) {
    return start + (end - start) * amount;
}

float smoothProgress(float progress) {
    float limited = limitToUnitRange(progress);
    return limited * limited * (3.0f - 2.0f * limited);
}

float calculateManScale() {
    return (HORIZON_Y - manY) / (HORIZON_Y - MAN_FEET_Y);
}

void drawRectangle(float left, float bottom, float right, float top) {
    glBegin(GL_QUADS);
    glVertex2f(left, bottom);
    glVertex2f(right, bottom);
    glVertex2f(right, top);
    glVertex2f(left, top);
    glEnd();
}

void drawQuad(float x1, float y1, float x2, float y2,
              float x3, float y3, float x4, float y4) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glVertex2f(x3, y3);
    glVertex2f(x4, y4);
    glEnd();
}

void drawTriangle(float x1, float y1, float x2, float y2, float x3, float y3) {
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glVertex2f(x3, y3);
    glEnd();
}

void drawThickLine(float x1, float y1, float x2, float y2, float thickness) {
    float changeX = x2 - x1;
    float changeY = y2 - y1;
    float length = std::sqrt(changeX * changeX + changeY * changeY);
    if (length <= 0.0f) return;

    float sideX = -changeY / length * thickness / 2.0f;
    float sideY = changeX / length * thickness / 2.0f;
    drawQuad(x1 + sideX, y1 + sideY, x1 - sideX, y1 - sideY,
             x2 - sideX, y2 - sideY, x2 + sideX, y2 + sideY);
}

void drawRectangleOutline(float left, float bottom, float right, float top, float thickness) {
    float half = thickness / 2.0f;
    drawRectangle(left - half, bottom - half, right + half, bottom + half);
    drawRectangle(left - half, top - half, right + half, top + half);
    drawRectangle(left - half, bottom - half, left + half, top + half);
    drawRectangle(right - half, bottom - half, right + half, top + half);
}

void drawEllipse(float centerX, float centerY, float radiusX, float radiusY) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 60; i++) {
        float angle = 2.0f * PI * i / 60.0f;
        glVertex2f(centerX + radiusX * std::cos(angle), centerY + radiusY * std::sin(angle));
    }
    glEnd();
}

void drawCircle(float centerX, float centerY, float radius) {
    drawEllipse(centerX, centerY, radius, radius);
}

void drawFloor() {
    glBegin(GL_POLYGON);
    glColor3ub(224, 206, 200);
    glVertex2f(0, 0);
    glVertex2f(100, 0);
    glColor3ub(206, 184, 178);
    glVertex2f(100, 19);
    glVertex2f(84, 24);
    glVertex2f(20, 24);
    glVertex2f(0, 19);
    glEnd();

    glColor3ub(190, 166, 160);
    for (int i = -3; i <= 9; i++) {
        float bottomX = 3.0f + 14.0f * i;
        float topX = blendValues(bottomX, 52.0f, DOORWAY_Y / HORIZON_Y);
        drawThickLine(bottomX, 0, topX, DOORWAY_Y, 0.18f);
    }
    drawRectangle(0, 5.9f, 100, 6.1f);
    drawRectangle(0, 11.9f, 100, 12.1f);
    drawRectangle(0, 16.4f, 100, 16.6f);
    drawRectangle(8, 20.4f, 92, 20.6f);
}

void drawCeiling() {
    glBegin(GL_QUADS);
    glColor3ub(158, 152, 148);
    glVertex2f(0, 60);
    glVertex2f(100, 60);
    glColor3ub(188, 181, 175);
    glVertex2f(84, 46);
    glVertex2f(20, 46);
    glEnd();

    glColor3ub(140, 133, 129);
    drawThickLine(35, 60, 41, 46, 0.18f);
    drawThickLine(65, 60, 62, 46, 0.18f);
    drawThickLine(0, 60, 20, 46, 0.35f);
    drawThickLine(20, 46, 84, 46, 0.35f);
    drawThickLine(84, 46, 100, 60, 0.35f);
}

void drawCeilingLights() {
    glColor3ub(255, 253, 240);
    drawQuad(18, 58, 24, 58, 25, 55, 20, 55);
    drawQuad(84, 58, 90, 58, 88, 55, 83, 55);
}

void drawSideWalls() {
    glColor3ub(214, 200, 186);
    drawQuad(0, 19, 20, 24, 20, 46, 0, 60);
    drawQuad(100, 19, 84, 24, 84, 46, 100, 60);
    glColor3ub(128, 70, 58);
    drawQuad(0, 19, 20, 24, 20, 25.5f, 0, 21);
    drawQuad(100, 19, 84, 24, 84, 25.5f, 100, 21);
}

void drawBackWall() {
    glColor3ub(224, 211, 197);
    drawRectangle(20, 24, 22, 46);
    drawRectangle(22, 39, 29, 46);
    drawRectangle(29, 24, 84, 46);

    glColor3ub(120, 184, 210);
    drawRectangle(35, 30, 53, 42);
    drawRectangle(60, 30, 70, 42);
    drawRectangle(77, 30, 83, 42);

    glColor3ub(96, 150, 88);
    drawRectangle(35, 30, 53, 32.5f);
    drawRectangle(60, 30, 70, 32.5f);
    drawRectangle(77, 30, 83, 32.5f);

    glColor3ub(236, 230, 222);
    for (int x = 41; x <= 47; x += 6) {
        drawRectangle(x - 0.3f, 30, x + 0.3f, 42);
    }
    drawRectangle(64.7f, 30, 65.3f, 42);
    drawRectangle(79.7f, 30, 80.3f, 42);
}

void drawPlatformBeyondDoorway() {
    glColor3ub(150, 200, 222);
    drawRectangle(22, 24, 29, 39);
    glColor3ub(226, 228, 232);
    drawRectangle(22, 27, 29, 35);
    glColor3ub(10, 110, 70);
    drawRectangle(22, 33.5f, 29, 35);
    glColor3ub(206, 40, 48);
    drawRectangle(22, 27, 29, 28);
    glColor3ub(52, 78, 98);
    drawRectangle(22.6f, 30, 25, 33);
    drawRectangle(26, 30, 28.4f, 33);
    glColor3ub(196, 182, 176);
    drawRectangle(22, 24, 29, 27);
    glColor3ub(240, 190, 40);
    drawRectangle(22, 26.2f, 29, 26.8f);
}

void drawPlatformDoorFrame() {
    glColor3ub(92, 98, 108);
    drawRectangle(21.6f, 24, 22.2f, 39.4f);
    drawRectangle(28.8f, 24, 29.4f, 39.4f);
    drawRectangle(21.6f, 38.8f, 29.4f, 39.4f);
}

void drawColumn(float left, float bottom, float right, float top) {
    float shadeEdge = blendValues(left, right, 0.35f);
    glColor3ub(170, 152, 138);
    drawRectangle(left, bottom, shadeEdge, top);
    glColor3ub(234, 216, 196);
    drawRectangle(shadeEdge, bottom, right, top);
    glColor3ub(182, 166, 152);
    drawRectangle(left - 0.4f, bottom, right + 0.4f, bottom + 1.4f);
    glColor3ub(74, 68, 66);
    drawRectangleOutline(left, bottom, right, top, 0.2f);
}

void drawStationColumns() {
    drawColumn(29, 24, 34, 60);
    drawColumn(54, 24, 59, 50);
    drawColumn(71, 24, 76, 50);
}

void drawWindow(float left, float bottom, float right, float top) {
    float middle = (left + right) / 2.0f;
    glColor3ub(104, 172, 204);
    drawRectangle(left, bottom, right, top);
    glColor3ub(218, 202, 164);
    drawRectangle(left + 0.8f, bottom, left + 3, bottom + 5.5f);
    drawRectangle(middle + 0.8f, bottom, middle + 3, bottom + 4);
    glColor3ub(88, 152, 74);
    drawRectangle(left, bottom, right, bottom + 1.8f);
    glColor3ub(244, 240, 232);
    drawRectangle(middle - 0.2f, bottom, middle + 0.2f, top);
    glColor3ub(84, 84, 90);
    drawRectangleOutline(left, bottom, right, top, 0.35f);
}

void drawStationWindows() {
    drawWindow(2, 38, 10, 48);
    drawWindow(91, 40, 99, 50);
}

void drawSignArrow() {
    drawTriangle(48, 53, 54, 53, 51, 56);
    drawRectangle(50, 51, 52, 53);
}

void drawEntryText() {
    const float stroke = 0.5f;
    drawThickLine(60, 55, 56.75f, 55, stroke);
    drawThickLine(57, 55, 57, 52, stroke);
    drawThickLine(56.75f, 52, 60, 52, stroke);
    drawThickLine(57, 53.5f, 59, 53.5f, stroke);

    drawThickLine(61, 51.75f, 61, 55.25f, stroke);
    drawThickLine(61, 55, 64, 52, stroke);
    drawThickLine(64, 51.75f, 64, 55.25f, stroke);

    drawThickLine(65, 55, 68, 55, stroke);
    drawThickLine(66.5f, 55, 66.5f, 51.75f, stroke);

    drawThickLine(69, 51.75f, 69, 55.25f, stroke);
    drawThickLine(69, 55, 72.25f, 55, stroke);
    drawThickLine(72, 55, 72, 53.5f, stroke);
    drawThickLine(72.25f, 53.5f, 69, 53.5f, stroke);
    drawThickLine(70.5f, 53.5f, 72, 51.8f, stroke);

    drawThickLine(73, 55.2f, 74.5f, 53.5f, stroke);
    drawThickLine(74.5f, 53.5f, 76, 55.2f, stroke);
    drawThickLine(74.5f, 53.7f, 74.5f, 51.75f, stroke);
}

void drawEntrySign() {
    glColor3ub(70, 66, 64);
    drawThickLine(48, 60, 48, 57, 0.4f);
    drawThickLine(76, 60, 76, 57, 0.4f);
    glColor3ub(11, 90, 58);
    drawRectangle(44, 50, 80, 57);
    glColor3ub(222, 236, 228);
    drawRectangleOutline(44.4f, 50.4f, 79.6f, 56.6f, 0.2f);
    glColor3ub(255, 255, 255);
    drawSignArrow();
    drawEntryText();
}

void drawPlant() {
    glBegin(GL_TRIANGLE_FAN);
    glColor3ub(34, 104, 40);
    glVertex2f(5.5f, 24);
    glColor3ub(82, 168, 56);
    glVertex2f(1, 27);
    glVertex2f(4, 28);
    glVertex2f(3, 33);
    glVertex2f(5.5f, 30);
    glVertex2f(8, 33);
    glVertex2f(7, 28);
    glVertex2f(10, 27);
    glEnd();

    glColor3ub(166, 76, 48);
    drawQuad(4, 20, 7, 20, 8, 24, 3, 24);
    glColor3ub(190, 96, 62);
    drawQuad(3.2f, 23.2f, 7.8f, 23.2f, 8, 24, 3, 24);
}

void drawStationBackground() {
    drawFloor();
    drawCeiling();
    drawCeilingLights();
    drawSideWalls();
    drawBackWall();
    drawPlatformDoorFrame();
    drawStationColumns();
    drawStationWindows();
    drawEntrySign();
    drawPlant();
}

void drawGateStructure(float left, float width) {
    float right = left + width;
    glColor3ub(134, 124, 118);
    drawQuad(right, 0, right + 7, 0, right + 7, 20, right, 16);
    glColor3ub(104, 95, 90);
    drawThickLine(right + 2.3f, 0, right + 2.3f, 17.2f, 0.18f);
    drawThickLine(right + 4.6f, 0, right + 4.6f, 18.5f, 0.18f);
    glColor3ub(206, 207, 218);
    drawQuad(left, 16, right, 16, right + 7, 20, left + 7, 20);
    glColor3ub(166, 168, 186);
    drawQuad(left + 2.4f, 16.9f, right + 0.4f, 16.9f, right + 4.6f, 19.3f, left + 6.6f, 19.3f);
    glColor3ub(226, 227, 234);
    drawRectangle(left, 0, right, 16);
    glColor3ub(118, 112, 110);
    drawRectangle(left + 0.5f, 0, right - 0.5f, 15.3f);

    glColor3ub(46, 46, 52);
    drawRectangleOutline(left, 0, right, 16, 0.2f);
    drawThickLine(left, 16, left + 7, 20, 0.2f);
    drawThickLine(left + 7, 20, right + 7, 20, 0.2f);
    drawThickLine(right, 16, right + 7, 20, 0.2f);
    drawThickLine(right + 7, 20, right + 7, 0, 0.2f);
}

void drawSuccessTick(float left) {
    glColor3ub(255, 255, 255);
    drawThickLine(left + 4.2f, 13.0f, left + 4.8f, 12.4f, 0.3f);
    drawThickLine(left + 4.7f, 12.4f, left + 5.7f, 13.6f, 0.3f);
}

void drawCardReader(float left, bool accepted) {
    glColor3ub(22, 24, 28);
    drawRectangle(left + 1.4f, 11.5f, left + 6.6f, 14.5f);
    if (accepted) {
        glColor3ub(24, 178, 84);
        drawRectangle(left + 2, 12, left + 6, 14);
        drawSuccessTick(left);
    } else {
        glColor3ub(58, 170, 220);
        drawRectangle(left + 2, 12, left + 6, 14);
        glColor3ub(216, 242, 251);
        drawRectangle(left + 2.5f, 12.4f, left + 4.4f, 13.6f);
    }
}

void drawGreenIndicator(float left, bool bright) {
    if (bright) glColor3ub(18, 240, 102);
    else glColor3ub(20, 88, 48);
    drawTriangle(left + 1, 7, left + 7, 7, left + 4, 10);
    drawRectangle(left + 3, 2, left + 5, 7);
}

void drawCardPunchingMachine(float left, bool hasReader, bool accepted, bool arrowBright) {
    glColor3ub(8, 9, 11);
    drawRectangle(left + 0.7f, 1, left + 7.3f, 10.8f);
    if (hasReader) drawCardReader(left, accepted);
    drawGreenIndicator(left, arrowBright);
}

void drawEntryGate(float left, bool hasReader, bool accepted, bool arrowBright) {
    drawGateStructure(left, 8);
    drawCardPunchingMachine(left, hasReader, accepted, arrowBright);
}

void drawLeftGate() {
    drawGateStructure(1, 5);
    glColor3ub(186, 188, 198);
    drawRectangle(2.8f, 0, 4.2f, 14.6f);
}

void drawFixedBarrier() {
    glColor3ub(150, 150, 158);
    drawRectangle(69, 15, 76, 17);
    drawRectangle(69, 6, 76, 8);
    glColor3ub(46, 46, 52);
    drawRectangleOutline(69, 15, 76, 17, 0.2f);
    drawRectangleOutline(69, 6, 76, 8, 0.2f);
}

void drawGateDoorPanel(float left, float right) {
    glColor4ub(150, 206, 226, 150);
    drawRectangle(left, 4.5f, right, 16);
    if (cardAccepted) glColor3ub(24, 190, 90);
    else glColor3ub(214, 52, 52);
    drawRectangle(left, 10.5f, right, 11.7f);
    glColor3ub(82, 92, 104);
    drawRectangleOutline(left, 4.5f, right, 16, 0.3f);
}

void drawSlidingGateDoors() {
    float panelWidth = blendValues(12.8f, 1.6f, gateOpening);
    drawGateDoorPanel(13.2f, 13.2f + panelWidth);
    drawGateDoorPanel(38.8f - panelWidth, 38.8f);
}

void drawFrontGates() {
    drawLeftGate();
    drawFixedBarrier();
    drawEntryGate(32, true, cardAccepted, cardAccepted);
    drawEntryGate(54, true, false, true);
    drawEntryGate(76, false, false, true);
}

void drawStandingMan(float x, float footY, float hipY,
                     int shirtRed, int shirtGreen, int shirtBlue) {
    float shoulderY = hipY + 9;
    float headY = hipY + 11.5f;

    glColor3ub(38, 40, 54);
    drawRectangle(x - 2.3f, footY + 0.4f, x - 0.3f, hipY + 0.2f);
    drawRectangle(x + 0.3f, footY + 0.4f, x + 2.3f, hipY + 0.2f);
    glColor3ub(20, 18, 20);
    drawEllipse(x - 1.4f, footY + 0.3f, 1.2f, 0.5f);
    drawEllipse(x + 1.4f, footY + 0.3f, 1.2f, 0.5f);

    glColor3ub(214, 140, 98);
    drawThickLine(x - 2.9f, shoulderY - 3, x - 4, hipY + 1, 1.1f);
    drawThickLine(x + 2.9f, shoulderY - 3, x + 4, hipY + 1, 1.1f);
    drawRectangle(x - 0.8f, shoulderY - 0.3f, x + 0.8f, shoulderY + 1);

    glColor3ub(shirtRed, shirtGreen, shirtBlue);
    drawThickLine(x - 2.2f, shoulderY - 0.5f, x - 3.3f, shoulderY - 4.8f, 1.6f);
    drawThickLine(x + 2.2f, shoulderY - 0.5f, x + 3.3f, shoulderY - 4.8f, 1.6f);
    drawRectangle(x - 2.5f, hipY, x + 2.5f, shoulderY);

    glColor3ub(214, 140, 98);
    drawCircle(x, headY, 2.5f);
    glColor3ub(18, 17, 20);
    drawEllipse(x, headY + 0.45f, 2.55f, 2.1f);
}

void drawStandingManBackpack(float x, float hipY) {
    glColor3ub(24, 48, 90);
    drawRectangle(x - 1.8f, hipY + 1, x + 1.8f, hipY + 8);
    glColor3ub(36, 66, 118);
    drawRectangle(x - 1.2f, hipY + 1.6f, x + 1.2f, hipY + 4.2f);
}

void drawShoulderBag(float x, float hipY) {
    glColor3ub(26, 27, 34);
    drawThickLine(x + 1.8f, hipY + 9, x - 1.8f, hipY + 2.5f, 0.4f);
    drawRectangle(x - 3.2f, hipY + 0.2f, x - 0.6f, hipY + 3);
}

void drawWoman() {
    glColor3ub(238, 190, 168);
    drawRectangle(49, 6.4f, 50, 11);
    drawRectangle(51, 6.4f, 52, 11);
    glColor3ub(70, 34, 30);
    drawEllipse(49.4f, 6.2f, 0.9f, 0.5f);
    drawEllipse(51.6f, 6.2f, 0.9f, 0.5f);

    glColor3ub(214, 140, 98);
    drawThickLine(49, 26, 47.5f, 18, 0.9f);
    drawThickLine(52, 26, 53.5f, 18, 0.9f);
    glColor3ub(240, 50, 128);
    drawThickLine(49.2f, 26.4f, 48, 20.5f, 1.3f);
    drawThickLine(51.8f, 26.4f, 53, 20.5f, 1.3f);
    drawQuad(48, 11, 53, 11, 52, 27, 49, 27);

    glColor3ub(18, 17, 20);
    drawCircle(50.5f, 29.5f, 2.5f);
    drawEllipse(50.5f, 26.5f, 1.9f, 3.6f);
}

void drawWaitingPassengers() {
    drawStandingMan(43, 20, 24, 86, 28, 82);
    drawStandingMan(65, 20, 24, 24, 84, 156);
    drawStandingMan(87, 20, 24, 228, 232, 246);
    drawStandingManBackpack(87, 24);
}

void drawNearbyPassengers() {
    drawWoman();
    drawStandingMan(95.5f, 4, 14, 68, 66, 140);
    drawShoulderBag(95.5f, 14);
}

void drawManLeg(float centerX, float swingAngle, float kneeAngle, float lift, bool isFarLeg) {
    glPushMatrix();
    glTranslatef(centerX, 4, 0);
    glScalef(1, 1 - lift, 1);
    glRotatef(swingAngle, 0, 0, 1);
    if (isFarLeg) glColor3ub(14, 48, 98);
    else glColor3ub(20, 64, 126);
    drawQuad(-2, 0.8f, 2, 0.8f, 1.7f, -7.4f, -1.7f, -7.4f);
    drawCircle(0, -7.4f, 1.7f);

    glTranslatef(0, -7.4f, 0);
    glRotatef(-kneeAngle, 0, 0, 1);
    drawQuad(-1.7f, 0, 1.7f, 0, 1.4f, -7.4f, -1.4f, -7.4f);
    glColor3ub(24, 22, 26);
    drawRectangle(-1.6f, -8.6f, 1.6f, -7.2f);
    drawEllipse(blendValues(1.2f, 0, turnAway), -8.0f, blendValues(2, 1.6f, turnAway), 0.6f);
    glPopMatrix();
}

void drawManLegs() {
    float step = std::sin(walkCycle) * walkStrength;
    float sideView = 1 - turnAway;
    float farKnee = limitToUnitRange(-std::cos(walkCycle)) * 34 * walkStrength * sideView;
    float nearKnee = limitToUnitRange(std::cos(walkCycle)) * 34 * walkStrength * sideView;
    float farLift = limitToUnitRange(step) * 0.16f * turnAway;
    float nearLift = limitToUnitRange(-step) * 0.16f * turnAway;

    drawManLeg(18, -step * 24 * sideView, farKnee, farLift, true);
    drawManLeg(23, step * 24 * sideView, nearKnee, nearLift, false);
    glColor3ub(20, 64, 126);
    drawRectangle(16, 3.4f, 25, 5.4f);
}

void drawManBody() {
    glColor3ub(122, 138, 230);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(20, 17);
    glVertex2f(16, 5);
    glVertex2f(25, 5);
    glVertex2f(25, 20);
    glVertex2f(26, 26);
    glVertex2f(22, 29);
    glVertex2f(18, 29);
    glVertex2f(15, 26);
    glVertex2f(16, 23);
    glVertex2f(16, 5);
    glEnd();
}

void drawManFace() {
    glColor3ub(224, 146, 104);
    drawCircle(20, 34, 5);
    drawTriangle(24.6f, 34.6f, 25.9f, 33, 24.6f, 32.4f);
    glColor3ub(20, 18, 20);
    drawEllipse(23, 34.6f, 0.4f, 0.55f);
    drawThickLine(22.2f, 35.9f, 23.9f, 36.2f, 0.3f);
    glColor3ub(158, 78, 58);
    drawThickLine(22.2f, 31.2f, 23.8f, 31.7f, 0.3f);
}

void drawManHair() {
    glColor3ub(16, 15, 18);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(20, 36);
    for (int i = 0; i <= 40; i++) {
        float angle = blendValues(0.6435f, PI, i / 40.0f);
        glVertex2f(20 + 5.2f * std::cos(angle), 34 + 5.2f * std::sin(angle));
    }
    glEnd();
    drawQuad(14.8f, 34, 20, 36, 18.4f, 32, 15.8f, 31);
    glColor3ub(206, 126, 88);
    drawEllipse(19, 33.2f, 0.8f, 1.2f);
}

void drawBackOfManHead() {
    glColor4f(0.06f, 0.06f, 0.07f, turnAway);
    drawEllipse(20, 34.5f, 5.3f, 5);
}

void drawManHead() {
    glColor3ub(206, 126, 88);
    drawRectangle(18.2f, 28.4f, 21.8f, 31);
    drawManFace();
    drawManHair();
    drawBackOfManHead();
    glColor3ub(232, 234, 250);
    drawQuad(18, 29, 22, 29, 22.6f, 28, 17.4f, 28);
}

void drawMetroCard(float handX, float handY) {
    glPushMatrix();
    glTranslatef(handX, handY, 0);
    glRotatef(blendValues(-70, 12, armRaise), 0, 0, 1);
    glColor3ub(250, 250, 250);
    drawRectangle(-0.5f, -0.8f, 2.1f, 0.8f);
    glColor3ub(10, 120, 72);
    drawRectangle(-0.5f, 0.1f, 2.1f, 0.6f);
    glColor3ub(214, 44, 52);
    drawRectangle(-0.5f, -0.5f, 2.1f, -0.2f);
    glPopMatrix();
}

void drawFarManArm(float swingAngle) {
    glPushMatrix();
    glTranslatef(16.5f, 25.5f, 0);
    glRotatef(swingAngle, 0, 0, 1);
    glColor3ub(206, 126, 88);
    drawQuad(-2.6f, -8, -0.4f, -8, -0.8f, -14.5f, -2.6f, -14.5f);
    glColor3ub(176, 180, 226);
    drawQuad(-1.4f, 0.6f, 1.4f, 0.4f, -0.2f, -8.6f, -2.9f, -8.6f);
    glPopMatrix();
}

void drawNearManArm(float swingAngle) {
    float elbowOuterX = blendValues(27.8f, 30, armRaise);
    float elbowOuterY = blendValues(17.5f, 19, armRaise);
    float handTopX = blendValues(27.4f, 36, armRaise);
    float handTopY = blendValues(10.5f, 14, armRaise);
    float handBottomX = blendValues(25, 35, armRaise);
    float handBottomY = blendValues(10.5f, 12, armRaise);
    float elbowInnerX = blendValues(24.9f, 28, armRaise);
    float elbowInnerY = blendValues(17, 15, armRaise);

    glPushMatrix();
    glTranslatef(25, 25, 0);
    glRotatef(swingAngle, 0, 0, 1);
    glTranslatef(-25, -25, 0);

    drawMetroCard(handTopX, handTopY - 0.8f);
    glColor3ub(224, 146, 104);
    drawQuad(elbowOuterX, elbowOuterY, handTopX, handTopY,
             handBottomX, handBottomY, elbowInnerX, elbowInnerY);
    glColor3ub(206, 208, 242);
    drawQuad(24, 24, 26, 26, elbowOuterX, elbowOuterY, 25, 20);
    drawTriangle(25, 20, elbowOuterX, elbowOuterY, elbowInnerX, elbowInnerY);
    drawTriangle(24, 24, 24.6f, 26.6f, 26, 26);
    glPopMatrix();
}

float calculateArmSwing() {
    float widestSwing = blendValues(22, 6, turnAway);
    return std::sin(walkCycle) * walkStrength * widestSwing * (1 - armRaise);
}

void drawManArms() {
    drawNearManArm(-calculateArmSwing());
}

void drawBackpack() {
    glColor3ub(20, 40, 78);
    drawThickLine(17, 23, 18, 29, 1.1f);
    drawThickLine(20, 23, 22, 29, 1.1f);

    glColor3ub(26, 52, 98);
    glBegin(GL_POLYGON);
    glVertex2f(16, 8);
    glVertex2f(20, 8);
    glVertex2f(22, 10);
    glVertex2f(22, 20);
    glVertex2f(20, 23);
    glVertex2f(16, 23);
    glVertex2f(14, 20);
    glVertex2f(14, 10);
    glEnd();

    glColor3ub(38, 70, 124);
    drawRectangle(16, 10, 20, 15);
    glColor3ub(14, 28, 56);
    drawRectangleOutline(16, 10, 20, 15, 0.2f);
    drawThickLine(16, 13.6f, 20, 13.6f, 0.2f);
    glColor3ub(240, 234, 200);
    drawRectangle(17, 18.6f, 19, 19.4f);
}

void drawMan() {
    float scale = calculateManScale();
    float bodyBounce = std::fabs(std::sin(walkCycle)) * 0.5f * walkStrength;

    glPushMatrix();
    glTranslatef(manX, manY, 0);
    glScalef(scale, scale, 1);
    glTranslatef(-MAN_CENTER_X, -MAN_FEET_Y, 0);

    drawManLegs();
    glTranslatef(0, bodyBounce, 0);
    drawFarManArm(calculateArmSwing());
    drawManBody();
    drawManHead();
    drawBackpack();
    drawManArms();
    glPopMatrix();
}

bool isManBeyondDoorway() {
    return manY >= DOORWAY_Y;
}

bool isManPastGateDoors() {
    return manY >= GATE_DOOR_Y;
}

void drawCompleteScene() {
    drawPlatformBeyondDoorway();
    if (manVisible && isManBeyondDoorway()) drawMan();

    drawStationBackground();
    drawWaitingPassengers();
    if (manVisible && isManPastGateDoors() && !isManBeyondDoorway()) drawMan();

    drawSlidingGateDoors();
    drawFrontGates();
    drawNearbyPassengers();
    if (manVisible && !isManPastGateDoors()) drawMan();
}

void changeState(AnimationState nextState) {
    currentState = nextState;
    stateSeconds = 0;
}

void resetAnimation() {
    manX = APPROACH_START_X;
    manY = APPROACH_START_Y;
    walkCycle = 0;
    walkStrength = 1;
    armRaise = 0;
    turnAway = 0;
    gateOpening = 0;
    cardAccepted = false;
    manVisible = true;
    changeState(APPROACHING);
}

void animateWalkingSteps(float distance) {
    walkCycle += distance / calculateManScale() * STEPS_PER_UNIT;
    if (walkCycle > 2 * PI) walkCycle = std::fmod(walkCycle, 2 * PI);
}

void animateManApproaching() {
    float previousX = manX;
    float remaining = 1 - limitToUnitRange(stateSeconds / APPROACH_SECONDS);
    float progress = 1 - remaining * remaining;

    manX = blendValues(APPROACH_START_X, MAN_CENTER_X, progress);
    manY = blendValues(APPROACH_START_Y, MAN_FEET_Y, smoothProgress(progress));
    walkStrength = smoothProgress(remaining * 4);
    animateWalkingSteps(manX - previousX);
    if (remaining <= 0) changeState(STOPPING);
}

void animateManStopping() {
    walkStrength = 0;
    walkCycle = 0;
    if (stateSeconds >= STOP_SECONDS) changeState(CARD_PUNCHING);
}

void animateCardPunching() {
    armRaise = smoothProgress(stateSeconds / ARM_RAISE_SECONDS);
    if (armRaise >= 1) {
        cardAccepted = true;
        changeState(CARD_VALIDATED);
    }
}

void animateCardValidation() {
    armRaise = 1 - smoothProgress((stateSeconds - CARD_HOLD_SECONDS) / ARM_LOWER_SECONDS);
    if (armRaise <= 0) changeState(GATE_OPENING);
}

void animateGateOpening() {
    gateOpening = smoothProgress(stateSeconds / GATE_MOVE_SECONDS);
    if (gateOpening >= 1) changeState(ENTERING);
}

void animateGateClosing() {
    gateOpening = 1 - smoothProgress(stateSeconds / GATE_MOVE_SECONDS);
    if (gateOpening <= 0) {
        cardAccepted = false;
        changeState(MOVING_TO_PLATFORM);
    }
}

void animateWalkingMan(float elapsedSeconds) {
    float distance = WALKING_SPEED * walkStrength * calculateManScale() * elapsedSeconds;

    if (manY < DOORWAY_Y) {
        float laneProgress = smoothProgress((manY - MAN_FEET_Y) / (0 - MAN_FEET_Y));
        manY += distance;
        manX = blendValues(MAN_CENTER_X, GATE_LANE_X, laneProgress);
    } else {
        manX += distance;
    }
    animateWalkingSteps(distance);
}

void animateManEntering(float elapsedSeconds) {
    walkStrength = smoothProgress(0.15f + stateSeconds);
    turnAway = smoothProgress(stateSeconds / 0.8f);
    animateWalkingMan(elapsedSeconds);
    if (manY >= GATE_CLEARED_Y) changeState(GATE_CLOSING);
}

void animateManMovingToPlatform(float elapsedSeconds) {
    if (isManBeyondDoorway()) {
        turnAway = limitToUnitRange(turnAway - 2 * elapsedSeconds);
    }
    animateWalkingMan(elapsedSeconds);
    if (manX >= PLATFORM_EXIT_X) {
        manVisible = false;
        changeState(WAITING_TO_RESTART);
    }
}

void updateAnimation(float elapsedSeconds) {
    stateSeconds += elapsedSeconds;

    switch (currentState) {
        case APPROACHING:
            animateManApproaching();
            break;
        case STOPPING:
            animateManStopping();
            break;
        case CARD_PUNCHING:
            animateCardPunching();
            break;
        case CARD_VALIDATED:
            animateCardValidation();
            break;
        case GATE_OPENING:
            animateGateOpening();
            break;
        case ENTERING:
            animateManEntering(elapsedSeconds);
            break;
        case GATE_CLOSING:
            animateWalkingMan(elapsedSeconds);
            animateGateClosing();
            break;
        case MOVING_TO_PLATFORM:
            animateManMovingToPlatform(elapsedSeconds);
            break;
        case WAITING_TO_RESTART:
            if (stateSeconds >= RESTART_DELAY_SECONDS) resetAnimation();
            break;
        default:
            resetAnimation();
            break;
    }
}

void handleAnimationTimer(int) {
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    float elapsedSeconds = (currentTime - previousFrameTime) / 1000.0f;
    previousFrameTime = currentTime;

    if (elapsedSeconds < 0) elapsedSeconds = 0;
    if (elapsedSeconds > LONGEST_FRAME_SECONDS) elapsedSeconds = LONGEST_FRAME_SECONDS;

    updateAnimation(elapsedSeconds);
    glutPostRedisplay();
    glutTimerFunc(FRAME_DELAY, handleAnimationTimer, 0);
}

void displayScene() {
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    drawCompleteScene();
    glutSwapBuffers();
}

void resizeWindow(int width, int height) {
    if (width < 1) width = 1;
    if (height < 1) height = 1;

    float scaleX = width / WORLD_WIDTH;
    float scaleY = height / WORLD_HEIGHT;
    float scale = scaleX < scaleY ? scaleX : scaleY;
    int viewWidth = static_cast<int>(WORLD_WIDTH * scale);
    int viewHeight = static_cast<int>(WORLD_HEIGHT * scale);
    if (viewWidth < 1) viewWidth = 1;
    if (viewHeight < 1) viewHeight = 1;

    glViewport((width - viewWidth) / 2, (height - viewHeight) / 2, viewWidth, viewHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WORLD_WIDTH, 0, WORLD_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
}

void initializeGraphics() {
    glClearColor(0.1f, 0.1f, 0.12f, 1);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("Dhaka Metro Rail - Card Punching and Entry");

    initializeGraphics();
    glutDisplayFunc(displayScene);
    glutReshapeFunc(resizeWindow);

    previousFrameTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(FRAME_DELAY, handleAnimationTimer, 0);
    glutMainLoop();
    return 0;
}
