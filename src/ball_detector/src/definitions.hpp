#pragma once

#include <stdint.h>

// Physical dimensions of the aruco marker placement and the actual playing field
constexpr uint32_t WIDTH_ARUCO_TOTAL_MM = 1350;
constexpr uint32_t HEIGHT_ARUCO_TOTAL_MM = 440;
constexpr uint32_t WIDTH_PLAYING_FIELD_MM = 1200;
constexpr uint32_t HEIGHT_PLAYING_FIELD_MM = 690;

constexpr float WIDTH_ARUCO_TOTAL_M = WIDTH_ARUCO_TOTAL_MM / 1000.0f;
constexpr float HEIGHT_ARUCO_TOTAL_M = HEIGHT_ARUCO_TOTAL_MM / 1000.0f;
constexpr float WIDTH_PLAYING_FIELD_M = WIDTH_PLAYING_FIELD_MM / 1000.0f;
constexpr float HEIGHT_PLAYING_FIELD_M = HEIGHT_PLAYING_FIELD_MM / 1000.0f;

typedef struct MOVE_COMMAND
{
    const int command = 0;
    int keeperTarget = 0;
    int defenseTarget = 0;
} MOVE_COMMAND __attribute__((packed));;

typedef struct HOME_COMMAND
{
    const int command = 1;
    float currentKeeperPos = 0;
    float currentDefensePos = 0;
} HOME_COMMAND __attribute__((packed));;
 
typedef struct ENABLE_AXIS_COMMAND
{
    const int command = 2;
} ENABLE_AXIS_COMMAND __attribute__((packed));;

typedef struct RESET_AXIS_COMMAND
{
    const int command = 3;
} RESET_AXIS_COMMAND __attribute__((packed));;

typedef struct SLOW_MOVE_COMMAND
{
    const int command = 4;
    int keeperTarget = 0;
    int defenseTarget = 0;
    float keeperSpeedTarget = 0.0f;
    float defenseSpeedTarget = 0.0f;
    float keeperAccelTarget = 0.0f;
    float defenseAccelTarget = 0.0f;
    float keeperEndSpeed = 0.0;
    float defenseEndSpeed = 0.0;
} SLOW_COMMAND __attribute__((packed));;
