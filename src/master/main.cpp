#include <Common.hpp>
#include <packet.hpp>

constexpr u8 MAX_MODULES = 12;

constexpr u8 MODULE_ENABLE_DATA = 2;
constexpr u8 MODULE_ENABLE_CLOCK = 3;
constexpr u8 MODULE_ENABLE_LATCH = 4;

static u16 ModuleSlots = 0;
static u16 UnsolvedModules = 0;

static u8 OpenedModule = 0;

static u8 moduleTypeTemp = 0;

static u16 getResponseTable[GetMaster::MAX_GET_REQUESTS];

static void setupBomb();
static void openModule(u8 moduleSlot);
static void closeModule();
static bool runRoutine(u16 routine, u8 moduleSlot);
static void throwException(u8 errorCode);
static void processPacket(u8 packetID, u16 packetWord);
static void processGetPacket(u16 packetWord);
static void processSetPacket(u16 packetWord);
static void processFlagPacket(u16 packetWord);
static void checkSolved();

inline void setupBomb()
{
    // READ WIDGETS

    for (u8 module = 1; module <= MAX_MODULES; module++)
    {
        if (!runRoutine(Routines::SETUP, module))
        {
            continue;
        }

        ModuleSlots |= 1 << module;

        if (moduleTypeTemp == static_cast<u8>(ModuleType::NORMAL))
        {
            UnsolvedModules |= 1 << module;
        }

    }

    if (!UnsolvedModules)
    {
        throwException(static_cast<u8>(Exception::INVALID_BOMB_SETUP));
    }
}

inline void openModule(const u8 moduleSlot)
{
    closeModule();

    emptyStream(Serial1);

    const u16 mask = 1 << moduleSlot;

    shiftOut(MODULE_ENABLE_DATA, MODULE_ENABLE_CLOCK, MSBFIRST, mask >> 8);
    shiftOut(MODULE_ENABLE_DATA, MODULE_ENABLE_CLOCK, MSBFIRST, mask);

    digitalWrite(MODULE_ENABLE_LATCH, HIGH);
    digitalWrite(MODULE_ENABLE_LATCH, LOW);

    OpenedModule = moduleSlot;

    delay(1);
}

inline void closeModule()
{
    delay(100);

    shiftOut(MODULE_ENABLE_DATA, MODULE_ENABLE_CLOCK, MSBFIRST, 0);
    shiftOut(MODULE_ENABLE_DATA, MODULE_ENABLE_CLOCK, MSBFIRST, 0);

    digitalWrite(MODULE_ENABLE_LATCH, HIGH);
    digitalWrite(MODULE_ENABLE_LATCH, LOW);

    OpenedModule = 0;

    delay(100);
}

inline bool runRoutine(const u16 routine, const u8 moduleSlot)
{
    u8 packetID;
    u16 packetWord;

    openModule(moduleSlot);

    sendPacket(Serial1, PacketID::ROUTINE, routine);

    if (!readPacketWait(Serial1, packetID, packetWord))
    {
        closeModule();
        return false;
    }

    if (packetID != PacketID::COMMUNICATION || packetWord != Communication::ACK)
    {
        closeModule();
        return false;
    }

    while (!(packetID == PacketID::COMMUNICATION && packetWord == Communication::END))
    {
        if (!readPacketWait(Serial1, packetID, packetWord))
        {
            closeModule();
            return false;
        }

        processPacket(packetID, packetWord);
    }
    closeModule();
    return true;
}

void throwException(const u8 errorCode)
{
    const u16 errorMessage = OpenedModule << 8 | errorCode;

    for (u8 module = 1; module <= MAX_MODULES; module++)
    {
        openModule(module);
        sendPacket(Serial1, PacketID::EXCEPTION, errorMessage);
    }

    while(true) {}
}

inline void checkSolved()
{
    if (UnsolvedModules)
    {
        return;
    }

    for (u8 module = 1; module <= 12; module++)
    {
        openModule(module);
        sendPacket(Serial1, PacketID::ROUTINE, Routines::DEFUSE);
    }

    while(true) {} // freeze (for now)
}

// MASTER PACKET PROCESSING

inline void processPacket(const u8 packetID, const u16 packetWord)
{
    switch (packetID)
    {
        case PacketID::COMMUNICATION:
        {
            return;
        }
        case PacketID::GET:
        {
            processGetPacket(packetWord);
            return;
        }
        case PacketID::SET:
        {
            processSetPacket(packetWord);
            return;
        }
        case PacketID::FLAG:
        {
            processFlagPacket(packetWord);
            return;
        }
        case PacketID::EXCEPTION:
        {
            throwException(packetWord);
            return;
        }
        default:
            return;
    }
}

inline void processGetPacket(const u16 packetWord)
{
    if (packetWord >= GetMaster::MAX_GET_REQUESTS)
    {
        throwException(static_cast<u8>(Exception::INVALID_GET));
        return;
    }
    sendPacket(Serial1, PacketID::RETURN, getResponseTable[packetWord]);
}

inline void processSetPacket(const u16 packetWord)
{
    if (packetWord >= GetMaster::MAX_GET_REQUESTS)
    {
        throwException(static_cast<u8>(Exception::INVALID_SET));
        return;
    }

    u8 funcPacketID;
    u16 funcPacketWord;

    if (!readPacketWait(Serial1, funcPacketID, funcPacketWord))
    {
        throwException(static_cast<u8>(Exception::TIMEOUT));
        return;
    }

    if (funcPacketID != PacketID::SET_VALUE)
    {
        throwException(static_cast<u8>(Exception::INVALID_SET));
    }

    getResponseTable[packetWord] = funcPacketWord;
}

inline void processFlagPacket(const u16 packetWord)
{
    if (packetWord & static_cast<u16>(Flags::SOLVE))
    {
        UnsolvedModules &= ~(1 << OpenedModule);
        checkSolved();
    }
    sendPacket(Serial1, PacketID::RETURN, 0);
}

void setup()
{
    pinMode(2, OUTPUT);
    pinMode(3, OUTPUT);
    pinMode(4, OUTPUT);

    Serial.begin(BAUD_RATE);
    Serial1.begin(BAUD_RATE);

    delay(100);
    setupBomb();
}

void loop()
{
    for (u8 module = 1; module <= MAX_MODULES; module++)
    {
        if (!(ModuleSlots & 1 << module))
        {
            continue;
        }

        runRoutine(Routines::UPDATE, module);
    }
}