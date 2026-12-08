-- Log Scrubber: deletes every log on a computer, one at a time.
-- Run it, then click a log on a computer's log screen.

local uplink = require("uplink")
local world  = uplink.world

uplink.software.define {
  name = "Log_Scrubber",
  type = "security",              -- Shown with the other log tools
  icon = "software/log.tif",
  follow_mouse = true,            -- Window follows the mouse until it's pointed at something

  versions = {
    { version = 1, cost = 3000, size = 2,
      description = "LOG SCRUBBER V1.0\nTYPE: software.Security\n\n" ..
                    "Deletes every log on the target computer, one at a time.\n" ..
                    "Point it at any log on a log screen." },
    { version = 2, cost = 7500, size = 3,
      description = "LOG SCRUBBER V2.0\nTYPE: software.Security\n\n" ..
                    "Deletes every log on the target computer, twice as fast as V1.0." },
  },

  on_target = function(tool, target)
    if target.kind ~= "logbank" or not target.ip then
      tool:set_caption("Point me at a log screen")
      return
    end
    tool.ip       = target.ip
    tool.ticks    = 0
    tool.deleted  = 0
    tool:set_caption("Scrubbing...")
  end,

  on_tick = function(tool, ticks)
    if not tool.ip then return end

    -- Stop if the player has disconnected from that computer
    if uplink.player.connected_ip() ~= tool.ip then
      tool:set_caption("Disconnected")
      tool.ip = nil
      return
    end

    tool.ticks = tool.ticks + ticks
    local per_log = 40 / tool.version           -- About 4 seconds a log at V1.0
    if tool.ticks < per_log then return end
    tool.ticks = 0

    -- Find the next log that isn't deleted yet
    local logs, remaining, next_log = world.logs(tool.ip), 0, nil
    for _, log in ipairs(logs) do
      if not log.deleted then
        remaining = remaining + 1
        next_log = next_log or log
      end
    end

    if not next_log then
      tool:set_progress(1)
      tool:set_caption("Clean (" .. tool.deleted .. " removed)")
      tool.ip = nil
      return
    end

    world.delete_log(tool.ip, next_log.index)
    tool.deleted = tool.deleted + 1
    tool:set_progress(tool.deleted / (tool.deleted + remaining - 1))
    tool:set_caption(remaining - 1 .. " logs left")
  end,
}
