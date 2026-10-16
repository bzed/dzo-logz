## Event Filters

Events control what gets logged. Logging every hit or step costs disk I/O on
high-pop servers, so each event can be switched off.

### Event names (default)

Set `settings.events_mask` to `"names"` and list the events in
`settings.events`, by the `event_type` name they have in the log lines.
The list is applied in order and a later entry wins:

* `"*"` enables all events.
* `"player.*"` enables every event of a namespace (`player.hit`, `player.kill`, ...).
* `"player.hit"` enables one event.
* A leading `-` disables instead: `"-action.start"`.
* Names are case-insensitive and `_` counts as `.`, so `PLAYER_HIT` works too.
  An entry that matches no event is reported in the script log and ignored.

* **Example**: `"events": ["*", "-action.start", "-entity.kill"]`
  logs everything except action starts and item kills.
* **Example**: `"events": ["system.*", "player.session", "player.chat"]`
  logs only system lines, sessions and chat.

### Legacy mask

Config files written before event names keep working with their
`settings.events_mask` value: letters (`"AFG"`, case-insensitive, events 1 to 26)
or a decimal sum of the legacy values (`33` = `system.game` + `player.session`;
`0` disables all). A legacy mask covers only the first 31 events in the table;
**events added later are never enabled by it**. Switch to `"names"` to use them.

`"-1"` (or `2147483647`, all bits) means all events. LogZ rewrites such a file
on load to `"events_mask": "names"` with `"events": ["*"]`, which keeps the
meaning and includes events added later.

### Reference Table [Logger/Event.c](./scripts/3_Game/LogZ/Logger/Event.c)
