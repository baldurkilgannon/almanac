.pragma library

// data/cities.tsv: time zones on the first line, then one place a line, largest
// first: search name, name, county (where a state has several of that name),
// region, US state code, country, latitude, longitude, zone number. The text is
// searched as it is; cutting 390,000 lines up would hold up the bar.

function parse(text) {
  text = String(text || "")
  return { zones: text.slice(0, text.indexOf("\n")).split("\t"), text: text }
}

// The same tidying the search names had: no accents or points, St. as Saint.
function plain(s) {
  return String(s).normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase()
    .replace(/[.'\u2019`]/g, "").replace(/[-\s]+/g, " ").trim()
    .replace(/^st /, "saint ").replace(/^ste /, "sainte ").replace(/^mt /, "mount ").replace(/^ft /, "fort ")
}

// Places whose name is `name` (`whole`) or starts with it, in any of `areas`:
// a county, region, state code or country.
function find(table, name, areas, whole, limit) {
  var out = [], needle = "\n" + name + (whole ? "\t" : ""), at = table.text.indexOf("\n") - 1
  while (out.length < limit && (at = table.text.indexOf(needle, at + 1)) !== -1) {
    var end = table.text.indexOf("\n", at + 1)
    var c = table.text.slice(at + 1, end === -1 ? undefined : end).split("\t")
    if (c.length < 9 || (!whole && c[0] === name)) continue
    var fits = areas.every(function(area) {
      return c[4].toLowerCase() === area || c[5].toLowerCase() === area || ((area === "usa" || area === "united states") && c[5] === "US")
        || (area.length > 2 && (plain(c[3]).indexOf(area) === 0 || plain(c[2]).indexOf(area) === 0))
    })
    if (!fits) continue
    var parts = [c[1]]
    if (c[2]) parts.push(c[2])
    if (c[3] && c[3] !== c[1]) parts.push(c[3])
    parts.push(c[5])
    out.push({ name: parts.join(", "), latitude: Number(c[6]), longitude: Number(c[7]), zone: table.zones[Number(c[8])] })
  }
  return out
}

function both(table, name, areas, limit) {
  if (name.length < 2) return []
  var out = find(table, name, areas, true, limit)
  return out.length < limit ? out.concat(find(table, name, areas, false, limit - out.length)) : out
}

// "austin", "austin, tx", "austin tx", "asheville north carolina usa".
function search(table, query, limit) {
  var parts = String(query).split(",").map(plain).filter(function(p) { return p !== "" })
  if (parts.length === 0) return []
  var found = both(table, parts[0], parts.slice(1), limit)
  if (found.length > 0 || parts.length > 1) return found
  var words = parts[0].split(" ")
  for (var n = 1; n <= 3 && n < words.length; n++) {
    var name = words.slice(0, -n).join(" "), tail = words.slice(-n)
    found = both(table, name, [tail.join(" ")], limit)
    if (found.length === 0 && n > 1) found = both(table, name, [tail.slice(0, -1).join(" "), tail[n - 1]], limit)
    if (found.length > 0) return found
  }
  return []
}

function validDate(s) {
  var m = /^(\d{4})-(\d{1,2})-(\d{1,2})$/.exec(String(s).trim())
  if (!m) return ""
  var d = new Date(Date.UTC(+m[1], +m[2] - 1, +m[3]))
  if (d.getUTCMonth() !== +m[2] - 1 || d.getUTCDate() !== +m[3] || +m[1] < 1900 || d.getTime() > Date.now()) return ""
  return d.toISOString().slice(0, 10)
}

function validTime(s) {
  var m = /^(\d{1,2}):(\d{2})$/.exec(String(s).trim())
  return m && +m[1] < 24 && +m[2] < 60 ? ("0" + m[1]).slice(-2) + ":" + m[2] : ""
}

// What the saved file holds, or null if any of it is not what it should be.
function validBirth(text) {
  try {
    var b = JSON.parse(text)
    // null counts as 0 in sums, which would put the birth in the sea off Ghana.
    if ([b.ms, b.latitude, b.longitude].some(function(n) { return typeof n !== "number" }) || !b.zone || typeof b.zone !== "string") return null
    if (!isFinite(b.ms) || !validDate(b.date) || !(Math.abs(b.latitude) <= 90) || !(Math.abs(b.longitude) <= 180)) return null
    return { ms: Number(b.ms), date: validDate(b.date), time: validTime(b.time || ""), timeKnown: b.timeKnown === true,
      place: String(b.place).slice(0, 200), zone: String(b.zone).slice(0, 64), latitude: Number(b.latitude), longitude: Number(b.longitude),
      sunSign: /^[a-z]{3,11}$/.test(b.sunSign) ? b.sunSign : "" }
  } catch (e) { return null }
}

// The date and time of a saved file that lacks the rest, to fill the form with.
function draft(text) {
  try {
    var b = JSON.parse(text), date = validDate(b.date || "")
    return date && !validBirth(text) ? { date: date, time: validTime(b.time || "") } : null
  } catch (e) { return null }
}
