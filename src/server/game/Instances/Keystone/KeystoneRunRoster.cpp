#include "KeystoneRunRoster.h"

KeystoneRunRoster::KeystoneRunRoster()
    : _frozen(false)
{
}

bool KeystoneRunRoster::AddMember(uint32 characterGuid)
{
    if (_frozen || !characterGuid || _members.size() >= MAX_MEMBERS)
        return false;

    return _members.insert(characterGuid).second;
}

bool KeystoneRunRoster::Freeze()
{
    if (_frozen || _members.size() != MAX_MEMBERS)
        return false;

    _frozen = true;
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
