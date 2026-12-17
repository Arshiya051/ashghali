/*
 * Keystone Pilot - immutable five-player run roster.
 *
 * Stores character GUIDs only; never retains Player pointers.
 * World/instance/group validation is performed by the caller before Freeze().
 */

#ifndef KEYSTONE_RUN_ROSTER_H
#define KEYSTONE_RUN_ROSTER_H

#include "Common.h"

#include <set>

class KeystoneRunRoster
{
public:
    static uint8 const MAX_MEMBERS = 5;

    KeystoneRunRoster();

    // Add only after the caller has validated the player's group and instance.
    // The roster cannot be changed after Freeze().
    bool AddMember(uint32 characterGuid);
    bool Freeze();

    bool IsFrozen() const { return _frozen; }
    bool IsMember(uint32 characterGuid) const;
    bool CanEnter(uint32 characterGuid) const;
    uint8 GetMemberCount() const { return uint8(_members.size()); }
    bool GetMemberGuid(uint8 index, uint32& characterGuid) const;

private:
    std::set<uint32> _members;
    bool _frozen;
};

#endif
