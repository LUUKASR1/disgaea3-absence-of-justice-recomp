/* Marca do controle ligado, para o launcher e para o jogo mostrarem os botoes certos. O XInput so diz que ha um controle; um DualShock ou DualSense
 * chega a ele pela Steam ou pelo DS4Windows, mas continua na lista de dispositivos do Windows com o numero da Sony. */
#include <vector>
static bool d3_sony_pad()
{
    static ULONGLONG next = 0; static bool found = false; const ULONGLONG now = GetTickCount64();
    if (now < next) return found;
    next = now + 2000; UINT n = 0; found = false;
    if (GetRawInputDeviceList(nullptr, &n, sizeof(RAWINPUTDEVICELIST)) || !n) return false;
    std::vector<RAWINPUTDEVICELIST> list(n); n = GetRawInputDeviceList(list.data(), &n, sizeof(RAWINPUTDEVICELIST));
    if (n == (UINT)-1) return false;
    for (UINT i = 0; i < n && !found; i++) { RID_DEVICE_INFO d{}; UINT size = d.cbSize = sizeof d;
        if (list[i].dwType == RIM_TYPEHID && (int)GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &d, &size) > 0)
            found = d.hid.dwVendorId == 0x054C && d.hid.usUsagePage == 1 && (d.hid.usUsage == 4 || d.hid.usUsage == 5); }
    return found;
}
