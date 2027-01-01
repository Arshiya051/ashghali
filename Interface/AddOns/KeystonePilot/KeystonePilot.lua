-- Keystone Pilot addon - Cataclysm 4.3.4 (Interface 40300)
-- Blizzard-style compact challenge tracker: timer, enemy forces, boss progress and affix icons.
local ADDON_NAME = "KeystonePilot"
local frame
local state = {
 active = false, dungeon = "Waiting for run", level = 0, elapsed = 0,
 timeLimit = 0, forces = 0, deaths = 0, bossesCompleted = 0,
 bossesRequired = 0, status = "IDLE", affixTier = 0,
 affixes = {}, countdown = 0, countdownActive = false
}
local affixDefinitions = {
 RAGING = { icon = "Interface\\Icons\\Ability_Warrior_Rampage", title = "Raging",
  description = "At 30% health or lower, eligible non-boss trash deals 2x damage and gains 30% melee attack speed.",
  exclusion = "Bosses, summons, pets, triggers, critters and guards are excluded.",
  note = "Legacy Pars-WoW affix." },
 SANGUINE = { icon = "Interface\\Icons\\Spell_Shadow_BloodBoil", title = "Sanguine",
  description = "Credited non-boss trash deaths leave a 180-second pool. Players take damage; hostile non-boss dungeon creatures are healed.",
  exclusion = "Bosses and temporary helpers are excluded from healing.",
  note = "Move enemies out of the pool and keep players clear of it." },
 BOLSTERING = { icon = "Interface\\Icons\\Ability_Warrior_BattleShout", title = "Bolstering",
  description = "When a non-boss enemy dies, nearby eligible trash gains 20% health and damage. Stacks up to five times.",
  exclusion = "Bosses and temporary helpers are excluded.", note = "Focus down packs together." },
 TYRANNICAL = { icon = "Interface\\Icons\\Ability_Warrior_Revenge", title = "Tyrannical",
  description = "Dungeon bosses gain 30% health and outgoing damage.", exclusion = "Trash is unaffected.", note = "Plan cooldowns for bosses." },
 BURSTING = { icon = "Interface\\Icons\\Spell_Shadow_BloodBoil", title = "Bursting",
  description = "Each credited trash death adds a stack, up to 10. Four seconds after the last death, each stack deals 5% of maximum health to the roster.",
  exclusion = "Only credited non-boss trash kills add stacks.", note = "Avoid chaining too many kills before the burst." },
 FORTIFIED = { icon = "Interface\\Icons\\Ability_Warrior_DefensiveStance", title = "Fortified",
  description = "Eligible non-boss dungeon trash gains 20% health and outgoing damage.", exclusion = "Bosses are unaffected.", note = "Control large trash pulls." },
 VOLCANIC = { icon = "Interface\\Icons\\Spell_Fire_Volcano", title = "Volcanic",
  description = "A warning erupts beneath a random roster member every 10 seconds. Players near the eruption take 10% maximum-health Fire damage.",
  exclusion = "Only original Keystone roster members are affected.", note = "Move out of the warning area." },
 BEGUILING = { icon = "Interface\\Icons\\Spell_Shadow_MindSteal", title = "Beguiling",
  description = "Eligible nearby trash gains a Dustwind attack-speed buff while the roster is nearby.",
  exclusion = "Bosses and non-force creatures are excluded.", note = "Prioritize dangerous packs." },
 AWAKENED = { icon = "Interface\\Icons\\Spell_Arcane_PortalStormwind", title = "Awakened",
  description = "Dungeon bosses gain 15% additional health and outgoing damage.", exclusion = "Trash is unaffected.", note = "Expect longer boss encounters." },
 STORMING = { icon = "Interface\\Icons\\Spell_Nature_Cyclone", title = "Storming",
  description = "A storm hazard appears near a random roster member every 15 seconds and detonates after a short warning.",
  exclusion = "Only original Keystone roster members are affected.", note = "Keep moving." },
 PRIDEFUL = { icon = "Interface\\Icons\\Spell_Holy_HolyBolt", title = "Prideful",
  description = "Every 20% Enemy Forces milestone grants the original roster a temporary critical-strike buff.",
  exclusion = "Only original Keystone roster members receive the buff.", note = "Use the buff to accelerate the next pull." },
 INFERNAL = { icon = "Interface\\Icons\\Spell_Fire_Fire", title = "Infernal",
  description = "Volcanic hazards occur less frequently but deal 15% maximum-health Fire damage.",
  exclusion = "Only original Keystone roster members are affected.", note = "Move out of the eruption." },
 ENCRYPTED = { icon = "Interface\\Icons\\INV_Misc_Rune_01", title = "Encrypted",
  description = "Credited trash kills and Enemy Forces milestones grant the original roster a temporary haste buff.",
  exclusion = "Only original Keystone roster members receive the buff.", note = "Use the haste window." },
 SHROUDED = { icon = "Interface\\Icons\\Spell_Shadow_Stealth", title = "Shrouded",
  description = "Credited trash kills grant the original roster a temporary haste buff.",
  exclusion = "Only original Keystone roster members receive the buff.", note = "Keep the pace between packs." },
 THUNDERING = { icon = "Interface\\Icons\\Spell_Nature_ChainLightning", title = "Thundering",
  description = "Every 20 seconds, a 2.5-second warning precedes a Nature pulse. Roster members take 4% maximum-health damage, increased to 10% when within 5 yards of another player.",
  exclusion = "Only original Keystone roster members are affected.", note = "Spread out before the pulse." },
 EXPLOSIVE = { icon = "Interface\\Icons\\Spell_Fire_SelfDestruct", title = "Explosive",
  description = "An explosive orb appears near a random roster member. Move within 2.5 yards to disarm it before it detonates.",
  exclusion = "Only original Keystone roster members can disarm the orb.", note = "Watch for the orb and react quickly." },
 GRIEVOUS = { icon = "Interface\\Icons\\Spell_Shadow_LifeDrain", title = "Grievous",
  description = "Players below 90% health suffer 2% maximum-health damage every second until healed above the threshold.",
  exclusion = "Only original Keystone roster members are affected.", note = "Keep the party healthy." },
 QUAKING = { icon = "Interface\\Icons\\Spell_Nature_Earthquake", title = "Quaking",
  description = "Every 20 seconds, a 2.5-second warning precedes a pulse. Roster members take 5% maximum-health damage, increased to 10% when within 5 yards of another player.",
  exclusion = "Only original Keystone roster members are affected.", note = "Avoid stacking during the pulse." },
 INSPIRING = { icon = "Interface\\Icons\\Spell_Holy_PowerWordFortitude", title = "Inspiring",
  description = "Eligible nearby trash gains a Windfury haste aura while the roster is nearby.",
  exclusion = "Bosses and non-force creatures are excluded.", note = "Prioritize empowered enemies." },
 NECROTIC = { icon = "Interface\\Icons\\Spell_DeathKnight_BloodPresence", title = "Necrotic",
  description = "Enemy creature hits apply a healing-reduction debuff to roster members.",
  exclusion = "Player pets and charmed creatures do not apply the debuff.", note = "Rotate defensive and healing cooldowns." },
 TEEMING = { icon = "Interface\\Icons\\Ability_Hunter_CallOfTheWild", title = "Teeming",
  description = "Each credited trash kill has a 25% chance to summon an additional temporary copy of that enemy. Up to 10 reinforcements can be active.",
  exclusion = "Summoned reinforcements do not grant Enemy Forces credit and cannot recursively trigger Teeming.", note = "Expect extra pressure during large pulls." },
 SKITTISH = { icon = "Interface\\Icons\\Ability_Rogue_FeignDeath", title = "Skittish",
  description = "Threat generated by original Keystone roster members and their controlled units is reduced by 75%.",
  exclusion = "Threat from non-roster units is unchanged.", note = "Tanks may need extra threat tools." }
}
local renderAccumulator = 0

local function FormatTime(seconds)
 seconds = math.max(0, math.floor(seconds or 0))
 return string.format("%02d:%02d", math.floor(seconds / 60), seconds % 60)
end

local function CreateAffixIcon(affixName)
 local definition = affixDefinitions[affixName]
 if not definition or not frame then return nil end
 local icon = CreateFrame("Frame", nil, frame)
 icon:SetWidth(28)
 icon:SetHeight(28)
 icon:EnableMouse(true)
 icon.texture = icon:CreateTexture(nil, "ARTWORK")
 icon.texture:SetAllPoints(icon)
 icon.texture:SetTexture(definition.icon or "Interface\\Icons\\INV_Misc_QuestionMark")
 icon.border = icon:CreateTexture(nil, "OVERLAY")
 icon.border:SetAllPoints(icon)
 icon.border:SetTexture("Interface\\Buttons\\UI-Quickslot2")
 icon:SetScript("OnEnter", function(self)
  GameTooltip:SetOwner(self, "ANCHOR_TOP")
  GameTooltip:SetText(definition.title, 1, 0.82, 0.15)
  GameTooltip:AddLine(definition.description, 1, 1, 1, true)
  GameTooltip:AddLine(definition.exclusion, 0.8, 0.8, 0.8, true)
  GameTooltip:AddLine(definition.note, 0.8, 0.8, 0.8, true)
  GameTooltip:Show()
 end)
 icon:SetScript("OnLeave", function() GameTooltip:Hide() end)
 return icon
end

local function RenderAffixes()
 if not frame then return end
 for _, icon in pairs(frame.affixIcons) do icon:Hide() end
 local visible = 0
 for _, affixName in ipairs(state.affixes) do
  local icon = frame.affixIcons[affixName]
  if not icon then
   icon = CreateAffixIcon(affixName)
   if icon then frame.affixIcons[affixName] = icon end
  end
  if icon then
   visible = visible + 1
   icon:ClearAllPoints()
   icon:SetPoint("LEFT", frame.affixLabel, "RIGHT", 8 + ((visible - 1) * 34), 0)
   icon:Show()
  end
 end
 if visible == 0 then
  frame.affixLabel:SetText("ACTIVE AFFIXES")
 else
  frame.affixLabel:SetText("ACTIVE AFFIXES")
 end
end

local function Render()
 if not frame then return end
 if state.status == "IDLE" then frame:Hide(); return end

 frame.title:SetText(state.dungeon .. (state.level > 0 and ("  +" .. state.level) or ""))
 frame.status:SetText(state.status)

 local limit = math.max(1, state.timeLimit or 0)
 local remaining = math.max(0, limit - (state.elapsed or 0))
 local overtime = math.max(0, (state.elapsed or 0) - limit)
 frame.timerBar:SetMinMaxValues(0, limit)

 if state.status == "OVERTIME" or overtime > 0 then
  frame.timerBar:SetValue(0)
  frame.timerBar:SetStatusBarColor(0.82, 0.18, 0.16)
  frame.timerText:SetText("+" .. FormatTime(overtime))
  frame.timerCaption:SetText("OVERTIME")
 else
  frame.timerBar:SetValue(remaining)
  local ratio = remaining / limit
  if ratio > 0.50 then
   frame.timerBar:SetStatusBarColor(0.18, 0.62, 0.28)
  elseif ratio > 0.20 then
   frame.timerBar:SetStatusBarColor(0.82, 0.62, 0.18)
  else
   frame.timerBar:SetStatusBarColor(0.82, 0.20, 0.16)
  end
  frame.timerText:SetText(FormatTime(remaining))
  frame.timerCaption:SetText("TIME LEFT")
 end

 local forces = math.min(100, math.max(0, state.forces or 0))
 frame.forcesBar:SetMinMaxValues(0, 100)
 frame.forcesBar:SetValue(forces)
 if forces >= 100 then
  frame.forcesBar:SetStatusBarColor(0.18, 0.68, 0.30)
 elseif forces >= 80 then
  frame.forcesBar:SetStatusBarColor(0.82, 0.62, 0.18)
 else
  frame.forcesBar:SetStatusBarColor(0.78, 0.38, 0.16)
 end
 frame.forcesText:SetText(string.format("ENEMY FORCES  %d%%", forces))
 frame.progress:SetText(string.format("BOSSES  %d/%d       DEATHS  %d",
  state.bossesCompleted, state.bossesRequired, state.deaths))

 RenderAffixes()
 if state.countdownActive then
  frame.countdown:SetText(tostring(math.ceil(state.countdown)))
  frame.countdown:Show()
 else
  frame.countdown:SetText("")
  frame.countdown:Hide()
 end
 frame:Show()
end

local function ResetRun()
 state.active = false
 state.dungeon = "Waiting for run"
 state.level = 0
 state.elapsed = 0
 state.timeLimit = 0
 state.forces = 0
 state.deaths = 0
 state.bossesCompleted = 0
 state.bossesRequired = 0
 state.status = "IDLE"
 state.affixTier = 0
 state.affixes = {}
 state.countdown = 0
 state.countdownActive = false
end

local function ParseAffixes(value)
 local result = {}
 for name in string.gmatch(value or "", "[^|,%s]+") do
  name = string.upper(name)
  if affixDefinitions[name] then table.insert(result, name) end
 end
 return result
end

local function ParseMessage(message)
 if not message then return end
 message = message:gsub("|c%x%x%x%x%x%x%x%x", ""):gsub("|r", "")
 local payload = message:match("%[Keystone%]%s*(.*)")
 if not payload then return end

 local startName, startLevel = payload:match("^(.-)%s+%+(%d+)%s+has started!$")
 if startName then
  state.active = true
  state.dungeon = startName
  state.level = tonumber(startLevel) or 2
  state.timeLimit = 1800
  state.elapsed = 0
  state.forces = 0
  state.deaths = 0
  state.bossesCompleted = 0
  state.bossesRequired = 0
  state.status = "COUNTDOWN"
  state.affixTier = 0
  state.affixes = {}
  state.countdown = 10
  state.countdownActive = true
  Render()
  return
 end

 local command, rest = payload:match("^(%S+)%s*(.*)$")
 if command == "START" then
  local name, level, limit = rest:match("^(.-)%s+(%d+)%s+(%d+)$")
  if name then
   state.active = true
   state.dungeon = name
   state.level = tonumber(level) or 2
   state.timeLimit = tonumber(limit) or 1800
   state.elapsed = 0
   state.forces = 0
   state.deaths = 0
   state.bossesCompleted = 0
   state.bossesRequired = 0
   state.status = "COUNTDOWN"
   state.affixTier = 0
   state.affixes = {}
   state.countdown = 10
   state.countdownActive = true
  end
 elseif command == "PROGRESS" or command == "TICK" then
  local elapsed, forces, deaths, done, total =
   rest:match("^(%d+)%s+(%d+)%s+(%d+)%s+(%d+)%s+(%d+)$")
  if elapsed then
   state.elapsed = tonumber(elapsed)
   state.forces = tonumber(forces)
   state.deaths = tonumber(deaths)
   state.bossesCompleted = tonumber(done)
   state.bossesRequired = tonumber(total)
  end
 elseif command == "AFFIX_TIER" then
  local tier = rest:match("^(%d+)$")
  if tier then state.affixTier = tonumber(tier) or 0 end
 elseif command == "AFFIXES" then
  state.affixes = ParseAffixes(rest)
 elseif command == "STATE" then
  state.status = rest
  if rest == "RUNNING" then
   state.countdown = 0
   state.countdownActive = false
  end
 elseif command == "RUN_DEPLETED" then
  ResetRun()
 elseif command == "END" then
  state.countdown = 0
  state.countdownActive = false
  local level, status = rest:match("^(%d+)%s+(%S+)$")
  if level then state.level = tonumber(level) end
  state.status = status or "COMPLETED"
  state.active = false
 end
 Render()
end

local function CreateWindow()
 frame = CreateFrame("Frame", "KeystonePilotFrame", UIParent)
 frame:SetWidth(330)
 frame:SetHeight(192)
 frame:SetPoint("TOPRIGHT", UIParent, "TOPRIGHT", -235, -170)
 frame:SetFrameStrata("HIGH")
 frame:SetBackdrop({
  bgFile = "Interface\\Tooltips\\UI-Tooltip-Background",
  edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
  tile = true, tileSize = 16, edgeSize = 12,
  insets = { left = 4, right = 4, top = 4, bottom = 4 }
 })
 frame:SetBackdropColor(0.04, 0.04, 0.05, 0.92)
 frame:SetMovable(true)
 frame:EnableMouse(true)
 frame:RegisterForDrag("LeftButton")
 frame:SetScript("OnDragStart", function(self) self:StartMoving() end)
 frame:SetScript("OnDragStop", function(self) self:StopMovingOrSizing() end)

 frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
 frame.title:SetPoint("TOP", 0, -10)
 frame.status = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
 frame.status:SetPoint("TOP", frame.title, "BOTTOM", 0, -3)

 frame.timerCaption = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
 frame.timerCaption:SetPoint("TOP", frame.status, "BOTTOM", 0, -8)
 frame.timerBar = CreateFrame("StatusBar", nil, frame)
 frame.timerBar:SetWidth(300)
 frame.timerBar:SetHeight(24)
 frame.timerBar:SetPoint("TOP", frame.timerCaption, "BOTTOM", 0, -3)
 frame.timerBar:SetStatusBarTexture("Interface\\TargetingFrame\\UI-StatusBar")
 frame.timerBar:SetMinMaxValues(0, 1800)
 frame.timerBar:SetValue(1800)
 frame.timerBar.bg = frame.timerBar:CreateTexture(nil, "BACKGROUND")
 frame.timerBar.bg:SetAllPoints(frame.timerBar)
 frame.timerBar.bg:SetTexture("Interface\\TargetingFrame\\UI-StatusBar")
 frame.timerBar.bg:SetVertexColor(0.06, 0.06, 0.06, 0.95)
 frame.timerText = frame.timerBar:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
 frame.timerText:SetPoint("CENTER", frame.timerBar, "CENTER", 0, 0)

 frame.forcesBar = CreateFrame("StatusBar", nil, frame)
 frame.forcesBar:SetWidth(300)
 frame.forcesBar:SetHeight(16)
 frame.forcesBar:SetPoint("TOP", frame.timerBar, "BOTTOM", 0, -10)
 frame.forcesBar:SetStatusBarTexture("Interface\\TargetingFrame\\UI-StatusBar")
 frame.forcesBar:SetMinMaxValues(0, 100)
 frame.forcesBar:SetValue(0)
 frame.forcesBar.bg = frame.forcesBar:CreateTexture(nil, "BACKGROUND")
 frame.forcesBar.bg:SetAllPoints(frame.forcesBar)
 frame.forcesBar.bg:SetTexture("Interface\\TargetingFrame\\UI-StatusBar")
 frame.forcesBar.bg:SetVertexColor(0.06, 0.06, 0.06, 0.95)
 frame.forcesText = frame.forcesBar:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
 frame.forcesText:SetPoint("CENTER", frame.forcesBar, "CENTER", 0, 0)

 frame.progress = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
 frame.progress:SetPoint("TOP", frame.forcesBar, "BOTTOM", 0, -9)
 frame.affixLabel = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
 frame.affixLabel:SetPoint("TOPLEFT", frame.progress, "BOTTOMLEFT", 0, -9)
 frame.affixIcons = {}

 frame.countdown = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalHuge")
 frame.countdown:SetPoint("CENTER", UIParent, "CENTER", 0, 80)
 frame.countdown:SetTextColor(1, 0.75, 0.15)

 frame:Hide()
 Render()
end

local events = CreateFrame("Frame")
events:RegisterEvent("ADDON_LOADED")
events:RegisterEvent("CHAT_MSG_SYSTEM")
events:SetScript("OnEvent", function(_, event, ...)
 if event == "ADDON_LOADED" then
  local loaded = ...
  if loaded == ADDON_NAME then CreateWindow() end
 elseif event == "CHAT_MSG_SYSTEM" then
  ParseMessage(...)
 end
end)

if ChatFrame_AddMessageEventFilter then
 ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, message, ...)
  if message and message:find("%[Keystone%]") then
   ParseMessage(message)
   if message:find("has started!") or message:find("Run depleted:") then
    return false, message, ...
   end
   return true
  end
  return false, message, ...
 end)
end

events:SetScript("OnUpdate", function(_, elapsed)
 if not frame or not state.active then return end
 if state.countdownActive then
  state.countdown = math.max(0, state.countdown - elapsed)
  renderAccumulator = renderAccumulator + elapsed
  if renderAccumulator >= 0.05 then
   renderAccumulator = 0
   Render()
  end
  return
 end
 if state.status ~= "RUNNING" and state.status ~= "OVERTIME" then return end
 state.elapsed = state.elapsed + elapsed
 renderAccumulator = renderAccumulator + elapsed
 if renderAccumulator >= 0.25 then
  renderAccumulator = 0
  Render()
 end
end)

SLASH_KEYSTONEPILOT1 = "/keystone"
SlashCmdList.KEYSTONEPILOT = function()
 if not frame then CreateWindow() end
 if frame:IsShown() then
  frame:Hide()
  return
 end
 if not state.active and state.status == "IDLE" then
  state.dungeon = "Waiting for run"
  state.level = 0
  state.elapsed = 0
  state.timeLimit = 0
  state.forces = 0
  state.deaths = 0
  state.bossesCompleted = 0
  state.bossesRequired = 0
  state.status = "READY"
  state.affixTier = 0
  state.affixes = {}
  state.countdown = 0
  state.countdownActive = false
 end
 Render()
end
