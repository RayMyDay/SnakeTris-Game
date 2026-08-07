# SnakeTris-Game

SnakeTris-Game is an ESP32-based handheld game that combines two games in one program:

- **Snake** — a custom Snake implementation built from scratch
- **Tetris** — a block-falling game using the TFT display and controls

## Features

- Menu to switch between Snake, Tetris, and Credits
- TFT display rendering with hardware backlight control
- Button controls plus Bluetooth Low Energy (BLE) input support
- Sound effects for gameplay events

## Hardware / Libraries

This project is designed for an ESP32 setup and uses:

- `TFT_eSPI`
- `SPI`
- ESP32 BLE libraries

## Notes

- Use the menu to choose which game to play.
- In both games, pressing the configured menu input returns to the main menu.

## Credits

Created by Raymond Lin.
