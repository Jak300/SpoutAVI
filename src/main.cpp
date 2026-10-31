#define XPLM410
#include <string>

#include "XPLMProcessing.h"
#include "XPLMDisplay.h"
#include "XPLMUtilities.h"

#include "SimpleIni.h"
#include "spout_renderer.h"

CSimpleIni ini_parser;
spout_renderer spout;

XPLMAvionicsID DeviceHandle = nullptr;
XPLMFlightLoopID FlightLoopHandle = nullptr;
int speed = 0;
static std::string g_device_name;
static std::string g_device_id;


std::string GetSettingsPath() {
    char sysPath[512];
    XPLMGetSystemPath(sysPath);
    const std::string sep = XPLMGetDirectorySeparator();

    return std::string(sysPath) + "Aircraft" + sep + "Lange Aviation" + sep +
           "Antares_20E" + sep + "plugins" + sep + "NAV" + sep + "settings.ini";
}

void AvionicsDrawCallback(void* inRefcon) {
    spout.Receive_and_Render();
}

float AvionicsBrightnessCallback(float, float, float, void*) { return 1.0f; }

XPLMCreateAvionics_t GetAvionicsStruct(int width, int height, const std::string& dev_name, const std::string& dev_id) {
    XPLMCreateAvionics_t params = {
        .structSize                 = sizeof(params),
        .screenWidth                = width,
        .screenHeight               = height,
        .bezelWidth                 = width,
        .bezelHeight                = height,
        .screenOffsetX              = 0,
        .screenOffsetY              = 0,
        .drawOnDemand               = 1,
        .bezelDrawCallback          = nullptr,
        .drawCallback               = AvionicsDrawCallback,
        .bezelClickCallback         = nullptr,
        .bezelRightClickCallback    = nullptr,
        .bezelScrollCallback        = nullptr,
        .bezelCursorCallback        = nullptr,
        .screenTouchCallback        = nullptr,
        .screenRightTouchCallback   = nullptr,
        .screenScrollCallback       = nullptr,
        .screenCursorCallback       = nullptr,
        .keyboardCallback           = nullptr,
        .brightnessCallback         = AvionicsBrightnessCallback,
        .deviceID                   = const_cast<char*>(dev_id.c_str()),
        .deviceName                 = const_cast<char*>(dev_name.c_str()),
        .refcon                     = nullptr
    };

    return params;
}

float FlightLoopCallback(float inElapsedSinceLastCall, float inElapsedTimeSinceLastFlightLoop, int inCounter, void * inRefcon) {
    XPLMAvionicsNeedsDrawing(DeviceHandle);

    // In X-Plane, a negative flight loop interval means "run every N frames".
    // Positive values are seconds.
    if (speed <= 0) return -30.0f;
    return -static_cast<float>(speed);
}

PLUGIN_API int XPluginStart(
    char * outName,
    char * outSig,
    char * outDesc) 
{
    strcpy(outName, "XCSoar-NAV-Device");
    strcpy(outSig,  "antares.nav.device");
    strcpy(outDesc, "A plugin, which renders a SPOUT stream on a Avionics Device.");

    
    SI_Error rc = ini_parser.LoadFile(GetSettingsPath().c_str());
    if(rc < 0) return 0;
    
    int width, height;
    const char* res = ini_parser.GetValue("Settings", "device_resolution", nullptr);
    if (!res || sscanf(res, "%dx%d", &width, &height) != 2) return 0;

    g_device_name = ini_parser.GetValue("Settings", "device_name", "");
    if (g_device_name.empty())     return 0;

    g_device_id = ini_parser.GetValue("Settings", "device_id", "");
    if (g_device_id.empty())   return 0;

    std::string SpoutName = ini_parser.GetValue("Settings", "spout_name", "");
    if(SpoutName.empty())   return 0;

    const char* rate = ini_parser.GetValue("Settings", "refresh_rate", nullptr);
    if (!rate || sscanf(rate, "%d", &speed) != 1) return 0;

    bool error;
    bool flip = ini_parser.GetBoolValue("Settings", "flip_device", error);
    if(error) return 0;
    
    XPLMCreateFlightLoop_t FlightLoop_t = {
        .structSize = sizeof(XPLMCreateFlightLoop_t),
        .phase = xplm_FlightLoop_Phase_AfterFlightModel,
        .callbackFunc = FlightLoopCallback,
        .refcon = nullptr
    };

    XPLMCreateAvionics_t avionicsParams = GetAvionicsStruct(width, height, g_device_name, g_device_id);
    DeviceHandle = XPLMCreateAvionicsEx(&avionicsParams);
    if (DeviceHandle == nullptr) {
        return 0;
    }

    FlightLoopHandle = XPLMCreateFlightLoop(&FlightLoop_t);
    if (FlightLoopHandle == nullptr) {
        XPLMDestroyAvionics(DeviceHandle);
        DeviceHandle = nullptr;
        return 0;
    }

    XPLMScheduleFlightLoop(FlightLoopHandle, speed > 0 ? -static_cast<float>(speed) : -30.0f, 1);

    if (!spout.Init(width, height, flip, SpoutName)) {
        XPLMDestroyAvionics(DeviceHandle);
        XPLMDestroyFlightLoop(FlightLoopHandle);
        DeviceHandle = nullptr;
        FlightLoopHandle = nullptr;
        return 0;
    }

    return 1;
}

PLUGIN_API void XPluginStop(void) {
    spout.Shutdown();
    if (DeviceHandle != nullptr) {
        XPLMDestroyAvionics(DeviceHandle);
        DeviceHandle = nullptr;
    }
    if (FlightLoopHandle != nullptr) {
        XPLMDestroyFlightLoop(FlightLoopHandle);
        FlightLoopHandle = nullptr;
    }
}

PLUGIN_API int XPluginEnable(void) {
    return 1;
}

PLUGIN_API void XPluginDisable(void) {
    // Deactivate features here
}

PLUGIN_API void XPluginReceiveMessage(
    XPLMPluginID inFromWho,
    int inMessage,
    void * inParam) 
{

}