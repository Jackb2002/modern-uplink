-- Plant Evidence: an example code mod.
--
-- Adds a mission type (copy a file from one company's file server onto
-- another's) and loads a tool from tools/log_scrubber.lua.
--
-- main.lua runs once when the game starts. It can only register things:
-- the world doesn't exist yet, so world functions are used inside the
-- callbacks (generate, check, on_tick...), which run during the game.

local uplink = require("uplink")
local world  = uplink.world

uplink.missions.register {
  name       = "plant_evidence",

  -- Roughly 8% of new missions for Uplink ratings 3 (Novice) and above
  weight     = 8,
  min_rating = 3,

  -- Called when the game wants a new mission of this type. Return nil to
  -- skip this time (for example when there's no suitable target).
  generate = function(employer)
    local source = world.random_computer("internal")
    local target = world.random_computer("internal")
    if not source or not target or source == target then return nil end

    local sourcecomp = world.computer(source)
    local targetcomp = world.computer(target)
    if targetcomp.company == employer or sourcecomp.company == employer then return nil end

    -- Put the file to plant on the source computer
    local file = "Ledger_" .. uplink.random(1000, 9999) .. ".dat"
    world.add_file(source, file, 3, 0)

    local difficulty = uplink.random(3, 5)
    local payment    = difficulty * 1100 + uplink.random(0, 10) * 100

    return {
      description = "Plant incriminating files on a rival's file server",
      payment     = payment,
      difficulty  = difficulty,
      why_so_much_money = "The target must never find out who did this.",
      fulldetails =
        "Thank you for working for " .. employer .. ".\n\n" ..
        "Copy the file " .. file .. " from\n" ..
        "   " .. sourcecomp.name .. " (" .. source .. ")\n" ..
        "onto the file server of\n" ..
        "   " .. targetcomp.name .. " (" .. target .. ")\n\n" ..
        "Leave no trace. Reply to this email when it's done.\n\nEND",
      links = { source, target },
      -- Saved with the mission and handed back to check
      data  = { target = target, file = file },
    }
  end,

  -- Called when the player replies to the mission email.
  -- Return true when done, or false plus a reason that is emailed back.
  check = function(mission, reply)
    local target, file = mission.data.target, mission.data.file
    if world.has_file(target, file) then
      local comp = world.computer(target)
      if comp then
        uplink.news.post(comp.company .. " under investigation",
          "Investigators found falsified accounts (" .. file .. ") on a " ..
          comp.company .. " file server. The company denies any wrongdoing.")
      end
      return true
    end
    return false, "We checked the target system and " .. file .. " isn't there yet."
  end,
}

require("tools.log_scrubber")

uplink.log("ready")
