#include "KeystoneRunRoster.h"
#include "KeystoneDebugLog.h"

KeystoneRunRoster::KeystoneRunRoster()
    : _frozen(false)
{
}

bool KeystoneRunRoster::AddMember(uint32 characterGuid)
{
    KeystoneDebugLog("roster", "AddMember guid=%u frozen=%u current=%u", characterGuid, _frozen ? 1 : 0, uint32(_members.size()));

    if (_frozen || !characterGuid || _members.size() >= MAX_MEMBERS)
        return false;

    return _members.insert(characterGuid).second;
}

bool KeystoneRunRoster::Freeze()
{
    KeystoneDebugLog("roster", "Freeze requested frozen=%u members=%u", _frozen ? 1 : 0, uint32(_members.size()));

    if (_frozen || _members.size() != MAX_MEMBERS)
        return false;

    _frozen = true;
    KeystoneDebugLog("roster", "Roster frozen with %u members", uint32(_members.size()));
    return true;
}

bool KeystoneRunRoster::IsMember(uint32 characterGuid) const
{
    return characterGuid && _members.find(characterGuid) != _members.end();
}

bool KeystoneRunRoster::CanEnter(uint32 characterGuid) const
{
    // Reconnect is allowed for roster members. Late join is never allowed.
    return _frozen && IsMember(characterGuid);
}

bool KeystoneRunRoster::GetMemberGuid(uint8 index, uint32& characterGuid) const
{
    if (index >= _members.size())
        return false;

    std::set<uint32>::const_iterator itr = _members.begin();
    for (uint8 i = 0; i < index; ++i)
        ++itr;

    characterGuid = *itr;
    return true;
}
