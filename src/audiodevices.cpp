#include "audiodevices.h"

#include <windows.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propvarutil.h>

#include <QDebug>

#include <algorithm>

namespace {
QString endpointName(IMMDevice *device) {
    IPropertyStore *properties = nullptr;
    if (FAILED(device->OpenPropertyStore(STGM_READ, &properties)) || !properties) {
        return {};
    }
    PROPVARIANT value;
    PropVariantInit(&value);
    QString name;
    if (SUCCEEDED(properties->GetValue(PKEY_Device_FriendlyName, &value))
        && value.vt == VT_LPWSTR) {
        name = QString::fromWCharArray(value.pwszVal);
    }
    PropVariantClear(&value);
    properties->Release();
    return name;
}

QString endpointId(IMMDevice *device) {
    LPWSTR id = nullptr;
    if (FAILED(device->GetId(&id)) || !id) {
        return {};
    }
    const QString result = QString::fromWCharArray(id);
    CoTaskMemFree(id);
    return result;
}
}  // namespace

QList<AudioOutputDevice> AudioDevices::enumerate() {
    QList<AudioOutputDevice> result;

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool uninitialize = SUCCEEDED(hr);
    if (hr == RPC_E_CHANGED_MODE) {
        // Qt or another component already initialized COM in this thread.
        hr = S_OK;
    }
    if (FAILED(hr)) {
        return result;
    }

    IMMDeviceEnumerator *enumerator = nullptr;
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                          __uuidof(IMMDeviceEnumerator),
                          reinterpret_cast<void **>(&enumerator));
    if (FAILED(hr) || !enumerator) {
        if (uninitialize) CoUninitialize();
        return result;
    }

    QString defaultId;
    IMMDevice *defaultDevice = nullptr;
    if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole,
                                                       &defaultDevice))
        && defaultDevice) {
        defaultId = endpointId(defaultDevice);
        defaultDevice->Release();
    }

    IMMDeviceCollection *collection = nullptr;
    if (SUCCEEDED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE,
                                                  &collection))
        && collection) {
        UINT count = 0;
        collection->GetCount(&count);
        for (UINT index = 0; index < count; ++index) {
            IMMDevice *device = nullptr;
            if (FAILED(collection->Item(index, &device)) || !device) {
                continue;
            }
            AudioOutputDevice info;
            info.id = endpointId(device);
            info.name = endpointName(device);
            info.isDefault = !info.id.isEmpty() && info.id == defaultId;
            if (info.id.isEmpty()) {
                info.id = QStringLiteral("device-%1").arg(index);
            }
            if (info.name.isEmpty()) {
                info.name = QStringLiteral("Audio endpoint %1").arg(index + 1);
            }
            result.append(info);
            device->Release();
        }
        collection->Release();
    }

    enumerator->Release();
    if (uninitialize) CoUninitialize();

    std::sort(result.begin(), result.end(),
              [](const AudioOutputDevice &left, const AudioOutputDevice &right) {
                  if (left.isDefault != right.isDefault) return left.isDefault;
                  return left.name.localeAwareCompare(right.name) < 0;
              });
    return result;
}
