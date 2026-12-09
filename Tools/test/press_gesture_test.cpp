#include "../../Source/PTGameplay/Public/Input/PTPressGesture.h"
#include <cstdio>

int main()
{
    FPTPressGesture Gesture;
    int Passed = 0;
    auto Check = [&](bool Result) { if (Result) { ++Passed; } };
    Check(!Gesture.Release());
    Gesture.Begin();
    Check(Gesture.Release());
    Check(!Gesture.Release());
    Gesture.Begin();
    Check(Gesture.Hold());
    Check(!Gesture.Hold());
    Check(!Gesture.Release());
    Gesture.Begin();
    Gesture.Cancel();
    Check(!Gesture.Release());
    Check(!Gesture.Hold());
    Gesture.Begin();
    Check(Gesture.Hold());
    Gesture.Cancel();
    Check(!Gesture.Release());
    Gesture.Begin();
    Check(Gesture.Release());
    std::printf("PT_PRESS_GESTURE %d/11 passed\n", Passed);
    return Passed == 11 ? 0 : 1;
}
