-- Keystone Pilot addon - Cataclysm 4.3.4 (Interface 40300)
-- Compact Mythic+ objectives panel inspired by Blizzard's timer/forces tracker.
local ADDON_NAME="KeystonePilot"
local frame
local state={active=false,dungeon="Waiting for run",level=0,elapsed=0,timeLimit=0,forces=0,deaths=0,bossesCompleted=0,bossesRequired=0,status="IDLE",affixTier=0,raging=false,countdown=0,countdownActive=false}
local function FormatTime(seconds)
 seconds=math.max(0,math.floor(seconds or 0))
 return string.format("%02d:%02d",math.floor(seconds/60),seconds%60)
end
local function RenderAffixes()
 if not frame then return end
 if state.raging then frame.ragingIcon:Show() else frame.ragingIcon:Hide() end
 frame.ragingText:SetText(state.raging and "Raging" or "No active affix")
 frame.affixLabel:SetText(state.raging and "ACTIVE AFFIX" or "AFFIXES")
end
local function Render()
 if not frame then return end
 if state.status=="IDLE" then frame:Hide(); return end
 frame.title:SetText(state.dungeon..(state.level>0 and ("  +"..state.level) or ""))
 frame.status:SetText(state.status)
 local limit=math.max(1,state.timeLimit or 0)
 local remaining=math.max(0,limit-(state.elapsed or 0))
 local overtime=math.max(0,(state.elapsed or 0)-limit)
 frame.timerBar:SetMinMaxValues(0,limit)
 if state.status=="OVERTIME" or overtime>0 then
  frame.timerBar:SetValue(0); frame.timerBar:SetStatusBarColor(0.82,0.18,0.16)
  frame.timerText:SetText("OVERTIME  +"..FormatTime(overtime))
 else
  frame.timerBar:SetValue(remaining)
  local timeRatio=remaining/limit
  if timeRatio>0.50 then frame.timerBar:SetStatusBarColor(0.18,0.62,0.28)
  elseif timeRatio>0.20 then frame.timerBar:SetStatusBarColor(0.82,0.62,0.18)
  else frame.timerBar:SetStatusBarColor(0.82,0.20,0.16) end
  frame.timerText:SetText("TIME LEFT  "..FormatTime(remaining))
 end
 local forces=math.min(100,math.max(0,state.forces or 0))
 frame.forcesBar:SetMinMaxValues(0,100); frame.forcesBar:SetValue(forces)
 if forces>=100 then frame.forcesBar:SetStatusBarColor(0.18,0.68,0.30)
 elseif forces>=80 then frame.forcesBar:SetStatusBarColor(0.82,0.62,0.18)
 else frame.forcesBar:SetStatusBarColor(0.78,0.38,0.16) end
 frame.forcesText:SetText(string.format("ENEMY FORCES  %d%%",forces))
 frame.progress:SetText(string.format("BOSSES  %d/%d     DEATHS  %d",state.bossesCompleted,state.bossesRequired,state.deaths))
 RenderAffixes()
 if state.countdownActive then frame.countdown:SetText("PULL "..tostring(math.ceil(state.countdown))); frame.countdown:Show()
 else frame.countdown:SetText(""); frame.countdown:Hide() end
 frame:Show()
end
local function ParseMessage(message)
 message=message:gsub("|c%x%x%x%x%x%x%x%x",""):gsub("|r","")
 local payload=message:match("%[Keystone%]%s*(.*)")
 if not payload then return end
 local startName,startLevel=payload:match("^(.-)%s+%+(%d+)%s+has started!$")
 if startName then
  state.active=true; state.dungeon=startName; state.level=tonumber(startLevel) or 2
  state.timeLimit=1800; state.elapsed=0; state.forces=0; state.deaths=0
  state.bossesCompleted=0; state.bossesRequired=0; state.status="COUNTDOWN"
  state.affixTier=0; state.raging=false; state.countdown=10; state.countdownActive=true
  Render(); return
 end
 local command,rest=payload:match("^(%S+)%s*(.*)$")
 if command=="START" then
  local name,level,limit=rest:match("^(.-)%s+(%d+)%s+(%d+)$")
  if name then
   state.active=true; state.dungeon=name; state.level=tonumber(level) or 2
   state.timeLimit=tonumber(limit) or 1800; state.elapsed=0; state.forces=0
   state.deaths=0; state.bossesCompleted=0; state.bossesRequired=0
   state.status="COUNTDOWN"; state.affixTier=0; state.raging=false
   state.countdown=10; state.countdownActive=true
  end
 elseif command=="PROGRESS" or command=="TICK" then
  local elapsed,forces,deaths,done,total=rest:match("^(%d+)%s+(%d+)%s+(%d+)%s+(%d+)%s+(%d+)$")
  if elapsed then
   state.elapsed=tonumber(elapsed); state.forces=tonumber(forces); state.deaths=tonumber(deaths)
   state.bossesCompleted=tonumber(done); state.bossesRequired=tonumber(total)
  end
 elseif command=="AFFIX_TIER" then
  local tier=rest:match("^(%d+)$"); if tier then state.affixTier=tonumber(tier) or 0 end
 elseif command=="AFFIXES" then
  state.raging=rest:find("RAGING",1,true)~=nil
 elseif command=="STATE" then
  state.status=rest
  if rest=="RUNNING" then state.countdown=0; state.countdownActive=false end
 elseif command=="RUN_DEPLETED" then
  state.active=false; state.dungeon="Waiting for run"; state.level=0
  state.elapsed=0; state.timeLimit=0; state.forces=0; state.deaths=0
  state.bossesCompleted=0; state.bossesRequired=0; state.status="IDLE"
  state.affixTier=0; state.raging=false; state.countdown=0; state.countdownActive=false
 elseif command=="END" then
  state.countdown=0; state.countdownActive=false
  local level,status=rest:match("^(%d+)%s+(%S+)$")
  if level then state.level=tonumber(level) end
  state.status=status or "COMPLETED"; state.active=false
 end
 Render()
end
local function CreateWindow()
 frame=CreateFrame("Frame","KeystonePilotFrame",UIParent)
 frame:SetWidth(330); frame:SetHeight(205); frame:SetPoint("TOP",UIParent,"TOP",0,-145)
 frame:SetBackdrop({bgFile="Interface\\DialogFrame\\UI-DialogBox-Background",edgeFile="Interface\\Tooltips\\UI-Tooltip-Border",tile=true,tileSize=16,edgeSize=12,insets={left=4,right=4,top=4,bottom=4}})
 frame:SetMovable(true); frame:EnableMouse(true); frame:RegisterForDrag("LeftButton")
 frame:SetScript("OnDragStart",function(self) self:StartMoving() end)
 frame:SetScript("OnDragStop",function(self) self:StopMovingOrSizing() end)
 frame.title=frame:CreateFontString(nil,"OVERLAY","GameFontNormalLarge"); frame.title:SetPoint("TOP",0,-10)
 frame.status=frame:CreateFontString(nil,"OVERLAY","GameFontHighlightSmall"); frame.status:SetPoint("TOP",frame.title,"BOTTOM",0,-4)
 frame.timerBar=CreateFrame("StatusBar",nil,frame); frame.timerBar:SetWidth(300); frame.timerBar:SetHeight(18)
 frame.timerBar:SetPoint("TOP",frame.status,"BOTTOM",0,-9); frame.timerBar:SetStatusBarTexture("Interface\\TargetingFrame\\UI-StatusBar")
 frame.timerBar:SetMinMaxValues(0,1800); frame.timerBar:SetValue(1800)
 frame.timerBar.bg=frame.timerBar:CreateTexture(nil,"BACKGROUND"); frame.timerBar.bg:SetAllPoints(frame.timerBar)
 frame.timerBar.bg:SetTexture("Interface\\TargetingFrame\\UI-StatusBar"); frame.timerBar.bg:SetVertexColor(0.08,0.08,0.08,0.9)
 frame.timerText=frame.timerBar:CreateFontString(nil,"OVERLAY","GameFontHighlight"); frame.timerText:SetPoint("CENTER",frame.timerBar,"CENTER",0,0)
 frame.forcesBar=CreateFrame("StatusBar",nil,frame); frame.forcesBar:SetWidth(300); frame.forcesBar:SetHeight(15)
 frame.forcesBar:SetPoint("TOP",frame.timerBar,"BOTTOM",0,-8); frame.forcesBar:SetStatusBarTexture("Interface\\TargetingFrame\\UI-StatusBar")
 frame.forcesBar:SetStatusBarColor(0.22,0.68,0.28); frame.forcesBar:SetMinMaxValues(0,100); frame.forcesBar:SetValue(0)
 frame.forcesBar.bg=frame.forcesBar:CreateTexture(nil,"BACKGROUND"); frame.forcesBar.bg:SetAllPoints(frame.forcesBar)
 frame.forcesBar.bg:SetTexture("Interface\\TargetingFrame\\UI-StatusBar"); frame.forcesBar.bg:SetVertexColor(0.08,0.08,0.08,0.9)
 frame.forcesText=frame.forcesBar:CreateFontString(nil,"OVERLAY","GameFontHighlightSmall"); frame.forcesText:SetPoint("CENTER",frame.forcesBar,"CENTER",0,0)
 frame.progress=frame:CreateFontString(nil,"OVERLAY","GameFontHighlightSmall"); frame.progress:SetPoint("TOP",frame.forcesBar,"BOTTOM",0,-8)
 frame.affixLabel=frame:CreateFontString(nil,"OVERLAY","GameFontNormalSmall"); frame.affixLabel:SetPoint("TOP",frame.progress,"BOTTOM",0,-8)
 frame.ragingIcon=CreateFrame("Frame",nil,frame); frame.ragingIcon:SetWidth(26); frame.ragingIcon:SetHeight(26)
 frame.ragingIcon:SetPoint("TOP",frame.affixLabel,"BOTTOM",-22,-4); frame.ragingIcon:EnableMouse(true)
 frame.ragingIcon.texture=frame.ragingIcon:CreateTexture(nil,"ARTWORK"); frame.ragingIcon.texture:SetAllPoints(frame.ragingIcon)
 local _,_,icon=GetSpellInfo(8599); frame.ragingIcon.texture:SetTexture(icon or "Interface\\Icons\\Ability_Warrior_Rampage")
 frame.ragingIcon.border=frame.ragingIcon:CreateTexture(nil,"OVERLAY"); frame.ragingIcon.border:SetAllPoints(frame.ragingIcon)
 frame.ragingIcon.border:SetTexture("Interface\\Buttons\\UI-Quickslot2")
 frame.ragingIcon:SetScript("OnEnter",function(self)
  GameTooltip:SetOwner(self,"ANCHOR_TOP"); GameTooltip:SetText("Raging")
  GameTooltip:AddLine("At 30% health or lower, eligible non-boss trash deals 2x damage and gains 30% melee attack speed.",1,1,1,true)
  GameTooltip:AddLine("Bosses, summons, pets, triggers, critters and guards are excluded.",0.8,0.8,0.8,true)
  GameTooltip:AddLine("Crowd-control immunity is intentionally not included in this pilot.",0.8,0.8,0.8,true); GameTooltip:Show()
 end)
 frame.ragingIcon:SetScript("OnLeave",function() GameTooltip:Hide() end)
 frame.ragingText=frame:CreateFontString(nil,"OVERLAY","GameFontHighlight"); frame.ragingText:SetPoint("LEFT",frame.ragingIcon,"RIGHT",6,0)
 frame.countdown=frame:CreateFontString(nil,"OVERLAY","GameFontNormalHuge"); frame.countdown:SetPoint("CENTER",UIParent,"CENTER",0,80)
 frame.countdown:SetTextColor(1,0.75,0.15)
 frame:Hide(); Render()
end
local events=CreateFrame("Frame"); events:RegisterEvent("ADDON_LOADED"); events:RegisterEvent("CHAT_MSG_SYSTEM")
events:SetScript("OnEvent",function(_,event,...)
 if event=="ADDON_LOADED" then local loaded=...; if loaded==ADDON_NAME then CreateWindow() end
 elseif event=="CHAT_MSG_SYSTEM" then ParseMessage(...) end
end)
if ChatFrame_AddMessageEventFilter then
 ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM",function(_,_,message,...)
  if message and message:find("%[Keystone%]") then
   ParseMessage(message)
   if message:find("has started!") or message:find("Run depleted:") then return false,message,... end
   return true
  end
  return false,message,...
 end)
end
local renderAccumulator=0
events:SetScript("OnUpdate",function(_,elapsed)
 if not frame or not state.active then return end
 if state.countdownActive then
  state.countdown=math.max(0,state.countdown-elapsed); renderAccumulator=renderAccumulator+elapsed
  if renderAccumulator>=0.05 then renderAccumulator=0; Render() end
  return
 end
 if state.status~="RUNNING" and state.status~="OVERTIME" then return end
 state.elapsed=state.elapsed+elapsed; renderAccumulator=renderAccumulator+elapsed
 if renderAccumulator>=0.25 then renderAccumulator=0; Render() end
end)
SLASH_KEYSTONEPILOT1="/keystone"
SlashCmdList.KEYSTONEPILOT=function()
 if not frame then CreateWindow() end
 if frame:IsShown() then frame:Hide(); return end
 if not state.active and state.status=="IDLE" then
  state.dungeon="Waiting for run"; state.level=0; state.elapsed=0; state.timeLimit=0; state.forces=0
  state.deaths=0; state.bossesCompleted=0; state.bossesRequired=0
  state.status="READY"; state.affixTier=0; state.raging=false; state.countdown=0; state.countdownActive=false
 end
 Render()
end
