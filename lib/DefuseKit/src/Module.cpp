#include "Module.hpp"
#include "packet.hpp"

ModuleClass Module;

void ModuleClass::begin(ModuleType moduleType)
{
    _moduleType = static_cast<u8>(moduleType);

    Serial.begin(BAUD_RATE);
    pinMode(2, INPUT);
}

void ModuleClass::bindSetup(u16 &variable, u16 getRequest)
{
    if (_setupsCount == UINT16_MAX)
    {
        return;
    }

    _setupsCount++;
    Binding* next = static_cast<Binding*>
    (
        realloc(_setups, _setupsCount * sizeof(Binding))
    );

    if (next == nullptr)
    {
        _errorCode = static_cast<u8>(Exception::OUT_OF_MEMORY);
        return;
    }

    _setups = next;
    _setups[_setupsCount-1] = Binding{ &variable, getRequest };
}

void ModuleClass::bindUpdate(u16 &variable, u16 getRequest)
{
    if (_updatesCount == UINT16_MAX)
    {
        return;
    }

    _updatesCount++;
    Binding* next = static_cast<Binding*>
    (
        realloc(_updates, _updatesCount * sizeof(Binding))
    );

    if (next == nullptr)
    {
        _errorCode = static_cast<u8>(Exception::OUT_OF_MEMORY);
        return;
    }

    _updates = next;
    _updates[_updatesCount-1] = Binding{ &variable, getRequest };
}

void ModuleClass::bindReport(u16 &variable, u16 getRequest)
{
    if (_reportsCount == UINT16_MAX)
    {
        return;
    }

    _reportsCount++;
    Binding* next = static_cast<Binding*>
    (
        realloc(_reports, _reportsCount * sizeof(Binding))
    );

    if (next == nullptr)
    {
        _errorCode = static_cast<u8>(Exception::OUT_OF_MEMORY);
        return;
    }

    _reports = next;
    _reports[_reportsCount-1] = Binding{ &variable, getRequest };
}

void ModuleClass::setup()
{
    while (!_isSetup)
    {
        update();
    };
}

void ModuleClass::update()
{
    bool currentState = (digitalRead(2) == HIGH);

    if (currentState && !_commEnabled)
    {
        emptyStream(Serial);
    }

    _commEnabled = currentState;

    if (!_commEnabled)
    {
        return;
    }

    u8 packetID;
    u16 packetWord;

    if (readPacketWait(Serial, packetID, packetWord))
    {
        sendPacket(Serial, PacketID::COMMUNICATION, Communication::ACK);

        if (_errorCode != 0)
        {
            sendPacket(Serial, PacketID::EXCEPTION, _errorCode);
            return;
        }

        switch (packetID)
        {
            case PacketID::ROUTINE:
                {
                    _processRoutinePacket(packetWord);
                    break;
                }
            case PacketID::EXCEPTION:
                {
                    onException(packetWord);
                    break;
                }

            default:
                break;
        }
    }
}

void ModuleClass::solve()
{
    if (!solved)
    {
        _flags |= static_cast<u16>(Flags::SOLVE);
        solved = true;
    }
}

void ModuleClass::strike()
{
    _flags |= static_cast<u16>(Flags::STRIKE);
}

void ModuleClass::detonate()
{
    _flags |= static_cast<u16>(Flags::DETONATE);
}

/*
static void log(const u8 logValue, const u8 index)
{
    static u8 _logs[256]{};
    _logs[index] = logValue;
}
*/

void ModuleClass::error(const Exception errorCode)
{
    _errorCode = static_cast<u8>(errorCode);
}

void ModuleClass::_setup()
{
    for (u16 i = 0; i < _setupsCount; i++)
    {
        *(_setups[i].varPointer) = getAndSaveResponse(Serial, _setups[i].getRequest);
    }

    sendPacket(Serial, PacketID::COMMUNICATION, Communication::END);

    _isSetup = true;
}

void ModuleClass::_update()
{
    u8 packetID;
    u16 packetWord;

    if (_flags)
    {
        sendPacket(Serial, PacketID::FLAG, _flags);
        if (readPacketWait(Serial, packetID, packetWord) && packetID == PacketID::RETURN)
        {
            _flags = packetWord;
        }
    }

    for (u16 i = 0; i < _updatesCount; i++)
    {
        *(_updates[i].varPointer) = getAndSaveResponse(Serial, _updates[i].getRequest);
    }

    for (u16 i = 0; i < _reportsCount; i++)
    {
        sendPacket(Serial, PacketID::SET, _reports[i].getRequest);
        sendPacket(Serial, PacketID::SET_VALUE, *(_reports[i].varPointer));
    }

    sendPacket(Serial, PacketID::COMMUNICATION, Communication::END);
}

// PACKET PROCESSING

void ModuleClass::_processRoutinePacket(u16 packetWord)
{
    switch (packetWord)
    {
        case Routines::SETUP:
            {
                _setup();
                return;
            }
        case Routines::UPDATE:
            {
                _update();
                return;
            }
        case Routines::EXPLODE:
            {
                // ADD EXPLOSION LOGIC (like the coloured led or something)
                return;
            }
		case Routines::DEFUSE:
			{
				// ADD DEFUSE LOGIC (blink the status LED green)
				return;
			}
        default:
            {
                error(Exception::INVALID_ROUTINE);
                return;
            }
    }
}