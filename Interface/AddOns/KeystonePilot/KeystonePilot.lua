-- Keystone Pilot addon - Cataclysm 4.3.4 (Interface 40300)
-- UI transport for the pilot is deliberately chat-message based. The server
-- should emit the documented [Keystone] messages; no undocumented opcodes are used.

local ADDON_NAME = "KeystonePilot"
local PREFIX = "|cffd9a441[Keystone]|r"
local frame
local state = {
    active = false,
    dungeon = "Waiting for run",
    level = 0,
    elapsed = 0,
    timeLimit = 0,
    forces = 0,
    forcesRequired = 100,
    deaths = 0,
    bossesCompleted = 0,
    bossesRequired = 0,
    status = "IDLE",
    affixTier = 0,
    countdown = 0,
    countdownActive = false
}

local function FormatTime(seconds)
    seconds = math.max(0, math.floor(seconds or 0))
    return string.format("%02d:%02d", math.floor(seconds / 60), seconds % 60)
end

local function Render()
    if not frame then return end
    if state.status == "IDLE" then
        frame:Hide()
        return
    end
    frame.title:SetText(state.dungeon .. (state.level > 0 and ("  +" .. state.level) or ""))
    frame.status:SetText(state.status)
    frame.timer:SetText(FormatTime(state.elapsed) .. " / " .. FormatTime(state.timeLimit))
    frame.forces:SetText(string.format("Enemy Forces: %d%%", state.forces))
    frame.bosses:SetText(string.format("Bosses: %d/%d", state.bossesCompleted, state.bossesRequired))
    frame.deaths:SetText("Deaths: " .. state.deaths)
    if state.affixTier >= 2 then
        frame.affixes:SetText("Affixes: Raging")
    elseif state.affixTier == 1 then
        frame.affixes:SetText("Affix tier: 1")
    else
        frame.affixes:SetText("Affixes: none")
    end
    if state.countdownActive then
        frame.countdown:SetText("PULL " .. tostring(math.ceil(state.countdown)))
        frame.countdown:Show()
    else
        frame.countdown:SetText("")
        frame.countdown:Hide()
    end
    frame:Show()
end

local function ParseMessage(message)
    -- Wire format (server system messages):
    -- [Keystone] START mapName level timeLimitSeconds
    -- [Keystone] PROGRESS elapsedSeconds forcesPercent deaths bossesDone bossesTotal
    -- [Keystone] AFFIX_TIER 0|1|2|3
    -- [Keystone] STATE RUNNING|OVERTIME|COMPLETED|FAILED|INTERRUPTED|DEPLETED
    -- [Keystone] END resultLevel status
    message = message:gsub("|c%x%x%x%x%x%x%x%x", ""):gsub("|r", "")
    local payload = message:match("%[Keystone%]%s*(.*)")
    if not payload then return end

    -- The server's public start announcement is intentionally human-readable:
    -- "[Keystone] The Stonecore +2 has started!" (not "START ...").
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
            state.countdown = 10
            state.countdownActive = true
        end
    elseif command == "PROGRESS" or command == "TICK" then
        local elapsed, forces, deaths, bossesDone, bossesTotal = rest:match("^(%d+)%s+(%d+)%s+(%d+)%s+(%d+)%s+(%d+)$")
        if elapsed then
            state.elapsed = tonumber(elapsed)
            state.forces = tonumber(forces)
            state.deaths = tonumber(deaths)
            state.bossesCompleted = tonumber(bossesDone)
            state.bossesRequired = tonumber(bossesTotal)
        end
    elseif command == "AFFIX_TIER" then
        local tier = rest:match("^(%d+)$")
        if tier then state.affixTier = tonumber(tier) or 0 end
    elseif command == "STATE" then
        state.status = rest
        if rest == "RUNNING" then state.countdown = 0; state.countdownActive = false end
    elseif command == "RUN_DEPLETED" then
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
        state.countdown = 0
        state.countdownActive = false
    elseif command == "END" then
        state.countdown = 0
        state.countdownActive = false
        local resultLevel, status = rest:match("^(%d+)%s+(%S+)$")
        if resultLevel then state.level = tonumber(resultLevel) end
        state.status = status or "COMPLETED"
        state.active = false
    end
    Render()
end

local function CreateWindow()
    frame = CreateFrame("Frame", "KeystonePilotFrame", UIParent)
    frame:SetWidth(270)
    frame:SetHeight(155)
    frame:SetPoint("TOP", UIParent, "TOP", 0, -180)
    frame:SetBackdrop({
        bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background",
        edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
        tile = true, tileSize = 16, edgeSize = 12,
        insets = { left = 4, right = 4, top = 4, bottom = 4 }
    })
    frame:SetMovable(true)
    frame:EnableMouse(true)
    frame:RegisterForDrag("LeftButton")
    frame:SetScript("OnDragStart", function(self) self:StartMoving() end)
    frame:SetScript("OnDragStop", function(self) self:StopMovingOrSizing() end)

    frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    frame.title:SetPoint("TOP", 0, -12)
    frame.status = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    frame.status:SetPoint("TOP", frame.title, "BOTTOM", 0, -8)
    frame.countdown = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalHuge")
    frame.countdown:SetPoint("CENTER", UIParent, "CENTER", 0, 80)
    frame.countdown:SetTextColor(1, 0.75, 0.15)
    frame.timer = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
    frame.timer:SetPoint("TOP", frame.status, "BOTTOM", 0, -8)
    frame.forces = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    frame.forces:SetPoint("TOP", frame.timer, "BOTTOM", 0, -6)
    frame.bosses = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    frame.bosses:SetPoint("TOP", frame.forces, "BOTTOM", 0, -4)
    frame.deaths = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    frame.deaths:SetPoint("TOP", frame.bosses, "BOTTOM", 0, -4)
    frame.affixes = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    frame.affixes:SetPoint("TOP", frame.deaths, "BOTTOM", 0, -4)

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

-- Keystone protocol messages are UI transport, not player chat.
-- Parse them here as a fallback and suppress their display in chat frames.
if ChatFrame_AddMessageEventFilter then
    ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, message, ...)
        if message and message:find("%[Keystone%]") then
            ParseMessage(message)
            -- Keep the single human-readable start announcement in chat.
            if message:find("has started!") or message:find("Run depleted:") then
                return false, message, ...
            end
            return true
        end
        return false, message, ...
    end)
end

local renderAccumulator = 0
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

    -- Manual inspection mode: never show an empty/blank panel while idle.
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
        state.countdown = 0
        state.countdownActive = false
    end
    Render()
end
