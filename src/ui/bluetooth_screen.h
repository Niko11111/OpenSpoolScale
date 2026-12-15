#pragma once

// ============================================================
//  BLUETOOTH
//
//  The screen behind the Bluetooth tile on the Connection
//  screen: the master switch, and while it is on, the row into
//  the device list (ui/ble_devices_screen.cpp).
// ============================================================

void buildBluetoothScreen();
void closeBluetoothScreen();
// The rebuild after a toggle, from appLoop(): it deletes the screen the row
// sits on, so not from the row's own callback.
void handleBluetoothDeferredActions();

// Switched on, and the controller's memory is there to start it.
bool bluetoothReady();
// Switches Bluetooth on. False when that takes a restart first: the question
// is on the screen then, and the switch is written with the answer.
bool bluetoothTurnOn();
