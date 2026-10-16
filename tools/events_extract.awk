#!/usr/bin/awk -f

function trim(s) {
  sub(/^[[:space:]]+/, "", s)
  sub(/[[:space:]]+$/, "", s)
  return s
}

BEGIN {
  print "| Name (`settings.events`) | Legacy letter | Legacy decimal | Description |"
  print "| :--- | :---: | :---: | :--- |"
}

# Lines like: NAME = N, // description
/^[[:space:]]*[A-Z0-9_]+[[:space:]]*=[[:space:]]*[0-9]+,/ {
  name = $1
  val_str = $3
  sub(",", "", val_str)
  val = val_str + 0

  if (val < 1)
    next

  event = tolower(name)
  gsub("_", ".", event)

  # Event n is bit 1<<(n-1) of the legacy mask; letters A-Z cover events 1-26.
  letter = "-"
  decimal = "-"
  if (val <= 26)
    letter = sprintf("%c", 64 + val)
  if (val <= 31)
    decimal = sprintf("`%d`", 2 ^ (val - 1))

  desc = ""
  if (index($0, "//") > 0) {
    split($0, parts, "//")
    desc = trim(parts[2])
  }

  printf "| `%s` | **%s** | %s | %s |\n", event, letter, decimal, desc
}
