#pragma once

#include <QList>
#include <QString>

/// One active Windows render endpoint exposed to the audio settings UI.
struct AudioOutputDevice {
    QString id;
    QString name;
    bool isDefault = false;
};

/// Minimal Windows Core Audio endpoint enumeration.
///
/// The IDs are WASAPI endpoint IDs suitable for `wasapisink device=...`.
/// Enumeration is intentionally read-only and does not keep COM objects alive.
namespace AudioDevices {
QList<AudioOutputDevice> enumerate();
}
