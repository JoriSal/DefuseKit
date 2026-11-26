#ifndef MODULE_HPP
#define MODULE_HPP

#include "Common.hpp"
#include "packet.hpp"

typedef void (*ExceptionCallback)(u16);

class ModuleClass
{
public:

    bool solved = false;

    ExceptionCallback onException = [](u16) {};

    void begin(ModuleType moduleType);
    void setup();
    void update();

    void bindSetup(u16 &variable, u16 getRequest);
    void bindUpdate(u16 &variable, u16 getRequest);
    void bindReport(u16 &variable, u16 getRequest);

    void solve();
    void strike();
    void detonate();

    /*
    static void log(const u8 logValue, const u8 index)
    {
        static u8 _logs[256]{};
        _logs[index] = logValue;
    }
    */
    void error(const Exception errorCode);

private:
    bool _commEnabled = false;
    bool _isSetup = false;

    u16 _flags = 0;
    u8 _errorCode = 0;
    u8 _moduleType = static_cast<u8>(ModuleType::NONE);

    struct Binding
    {
        u16* varPointer;
        u16 getRequest;
    };

    Binding* _setups = nullptr;
    u16 _setupsCount = 0;

    Binding* _updates = nullptr;
    u16 _updatesCount = 0;

	Binding* _reports = nullptr;
	u16 _reportsCount = 0;

    void _setup();

    void _update();

    // PACKET PROCESSING

    void _processRoutinePacket(u16 packetWord);

};

extern ModuleClass Module;

#endif