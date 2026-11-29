# Blurred Calculator

> **Note:** Blurred Calculator is currently in **alpha**. While core features and automated tests are in place, please report any compositor-specific quirks or edge cases via GitHub Issues.

Frosted superellipse standard & scientific calculator for the **Blurred Desktop Suite** on Wayfire/Wayland.

## Features
- **Live Expression Evaluation:** Supports parentheses, `+ − × ÷ % ^`, `√`, `π`, `e`, `sin`, `cos`, `tan`, `ln`, `log`, and `Ans` with full keyboard input.
- **In-Display Calculation Tape:** Scrollable history inside the glass display card—click any past result to insert it into the active expression.
- **Live Theme Sync:** Automatically updates glass opacity, superellipse curves, and accent colors from `~/.config/blurred/theme.ini`.

## Build & Install
```bash
make
sudo make install
```
