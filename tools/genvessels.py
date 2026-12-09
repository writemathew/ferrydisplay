# Boat cards (tap a boat on the ferry map): the 21 active WSF vessels, verified 2026-12-08 (project doc claude/BOATS.md).
# Passengers = current WSF VesselWatch licence (crewing), not design capacity. Writes ferry_display/vessels.h.
V = [
 # name, class, built, rebuilt, builder, cars, people, length ft, knots, meaning, facts
 ("Tacoma", "JUMBO MARK II", 1997, 0, "Todd Pacific, Seattle", 202, 1791, 460, 18, "Lushootseed Tah-ho-mah, “snowy mountain” (Rainier)",
  ["Largest class in the fleet; second-longest double-ended ferries in the world.", "Lost all power off Bainbridge on July 29, 2014; out of service until March 2015.", "The name was tied to the mountain in Winthrop’s 1860s book The Canoe and the Saddle."]),
 ("Wenatchee", "JUMBO MARK II", 1998, 0, "Todd Pacific, Seattle", 202, 1791, 460, 18, "“river flowing from canyon”",
  ["North America’s largest hybrid-electric passenger vessel.", "Back on Seattle–Bainbridge July 18, 2025 after a 22-month, $133 million conversion.", "Had an engine fire in 2021."]),
 ("Puyallup", "JUMBO MARK II", 1999, 0, "Todd Pacific, Seattle", 202, 1791, 460, 18, "Lushootseed, “generous people”",
  ["Last of the Mark II trio; a fix for the vibration on her sisters went in before launch.", "Usually on Edmonds–Kingston; in spring 2026 the first Mark II to run to Bremerton.", "Also the name of a river and a glacier on Mt. Rainier."]),
 ("Spokane", "JUMBO", 1972, 2004, "Todd Shipyards, Seattle", 188, 1793, 440, 18, "Interior Salish, “children of the sun”",
  ["Launched April 14, 1972, billed as the world’s largest double-ended ferry.", "Originally carried 206 cars.", "At least seven earlier vessels carried the name Spokane."]),
 ("Walla Walla", "JUMBO", 1973, 2005, "Todd Shipyards, Seattle", 188, 1793, 440, 18, "“place of many waters”",
  ["Lost power and grounded off Lynwood Center, Bainbridge, April 15, 2023, with about 600 aboard.", "Cause: fungal growth in the fuel tanks clogged the filters.", "Also grounded on Bainbridge, in fog, in 1981."]),
 ("Kaleetan", "SUPER", 1967, 1999, "National Steel, San Diego", 144, 1195, 382, 17, "Chinook Jargon, “arrow”",
  ["Built in San Diego; usually on Seattle–Bremerton.", "One of two Super-class boats left; Hyak and Elwha retired in 2019 and 2020.", "She and Yakima are due to retire around 2028, if replacements arrive."]),
 ("Yakima", "SUPER", 1967, 2000, "National Steel, San Diego", 144, 1195, 382, 17, "Yakama, “people of the narrow river”",
  ["Christened May 20, 1967 at the same San Diego yard.", "In the San Juan Islands since 1999; her low wake suits the narrow passages.", "A fire in March 2016 blocked the Friday Harbor channel for hours."]),
 ("Tokitae", "OLYMPIC", 2014, 0, "Vigor, Seattle", 144, 1500, 362, 17, "Coast Salish, “nice day, pretty colors”",
  ["First Olympic-class ferry; on Mukilteo–Clinton from June 30, 2014.", "Tokitae was also the first name of an orca captured in Penn Cove, Whidbey Island.", "The class replaced the 1950s Evergreen State boats."]),
 ("Samish", "OLYMPIC", 2015, 0, "Vigor, Seattle", 144, 1500, 362, 17, "Samish, “giving people”",
  ["Maiden voyage to Friday Harbor on June 14, 2015.", "Christened May 20, 2015 in Anacortes.", "Named on November 13, 2012, the same day as Tokitae."]),
 ("Chimacum", "OLYMPIC", 2017, 0, "Vigor, Seattle", 144, 1500, 362, 17, "The Chemakum people, near Port Townsend",
  ["Joined the fleet April 7, 2017, third of four Olympic-class boats.", "Named for the gathering place of the Chemakum people.", "State law since 2001 requires WSF ferries to be built in Washington."]),
 ("Suquamish", "OLYMPIC", 2018, 0, "Vigor, Seattle", 144, 1500, 362, 17, "Lushootseed, “people of the clear salt water”",
  ["Last of the Olympic class; in service October 4, 2018.", "Her Tier 4 diesels were the cleanest in the fleet at launch.", "Summers on Mukilteo–Clinton, relief boat the rest of the year."]),
 ("Issaquah", "ISSAQUAH", 1979, 1989, "Marine Power & Equipment, Seattle", 124, 1196, 328, 16, "“place of the Squak people”",
  ["First of six built by Marine Power & Equipment.", "The class was first nicknamed the “Rainbow Class”; it faded as the early breakdowns piled up.", "First of her class to be refurbished; now among the fleet’s most reliable."]),
 ("Kitsap", "ISSAQUAH", 1980, 1992, "Marine Power & Equipment, Seattle", 124, 1196, 328, 16, "1800s chief of the Suquamish",
  ["In 1987, punk fans coming back from a Bremerton show rioted aboard: $40,000 in damage.", "Mostly a relief boat, filling in wherever she is needed.", "Car capacity expanded in 1992."]),
 ("Kittitas", "ISSAQUAH", 1980, 1990, "Marine Power & Equipment, Seattle", 124, 1196, 328, 16, "Tribe of central Washington, Yakama Nation",
  ["Second of her class, and the most trouble-free of the six early on.", "Ran Mukilteo–Clinton from the mid-1980s.", "Her original interior was yellow; now turquoise and orange."]),
 ("Cathlamet", "ISSAQUAH", 1981, 1993, "Marine Power & Equipment, Seattle", 124, 1196, 328, 16, "Kathlamet, “stone”",
  ["Hit the Fauntleroy dolphin on July 28, 2022; out of service eight months.", "NTSB: the master likely had a microsleep while docking.", "About 20 years on Mukilteo–Clinton until Tokitae arrived in 2014."]),
 ("Chelan", "ISSAQUAH", 1981, 2005, "Marine Power & Equipment, Seattle", 124, 1196, 328, 16, "Chelan, “deep water”",
  ["Refit to international SOLAS rules in 2005 to run Anacortes–Sidney, BC.", "The Sidney run stopped in 2020; WSF says not back before 2030.", "Has a duty-free area for the crossing."]),
 ("Sealth", "ISSAQUAH", 1982, 0, "Marine Power & Equipment, Seattle", 90, 1196, 328, 16, "Chief Seattle, Point Elliott Treaty, 1855",
  ["Last of the six, and the only one still in the original single-deck layout.", "Diverted in 2014 to stand by the powerless Tacoma.", "Her 2006 interior is the most distinctive of the sisters."]),
 ("Chetzemoka", "KWA-DI TABIL", 2010, 0, "Todd Pacific, Seattle", 64, 748, 274, 14, "S’Klallam chief near Port Townsend (d. 1888)",
  ["First of her class; in service November 2010.", "Built quickly after the 80-year-old Steel Electrics were pulled in 2007.", "Moved to Point Defiance–Tahlequah; her fixed propeller suited Keystone less."]),
 ("Salish", "KWA-DI TABIL", 2011, 0, "Todd Pacific, Seattle", 64, 748, 274, 14, "The Salishan peoples",
  ["Brought back two-boat service at Port Townsend in 2011, the first since 2007.", "Struggled to reach her 15.5-knot design speed, averaging about 13.", "Name sponsored by the San Juan County Council."]),
 ("Kennewick", "KWA-DI TABIL", 2011, 0, "Vigor, Seattle", 64, 748, 274, 14, "Sahaptin, “winter haven, grassy place”",
  ["In service February 14, 2012 on Port Townsend–Coupeville.", "Was first announced for the San Juan Islands.", "Her variable-pitch propeller handles Keystone conditions better."]),
 ("Tillikum", "EVERGREEN STATE", 1959, 1994, "Puget Sound Bridge & Dredging, Seattle", 87, 596, 310, 13, "Chinook Jargon, “friends, relatives”",
  ["Oldest boat in the fleet; the last of the three Evergreen State boats.", "Covered the reopened South Point–Lofall run after the Hood Canal Bridge sank in 1979.", "Scheduled to retire by 2035, at age 76."]),
]
def cs(s):  # C string with UTF-8 escapes, split after each escape so a following hex digit isn't swallowed
    out = ''
    for ch in s:
        if ord(ch) < 128: out += '\\"' if ch == '"' else ch
        else: out += ''.join('\\x%02X' % b for b in ch.encode('utf-8')) + '""'
    return '"' + out + '"'
L = ['// Generated by tools/genvessels.py: boat cards for the ferry map (verified 2026-12-08, see project doc BOATS.md).',
     '// Sources: WSF VesselWatch and Fleet Guide, Wikipedia, evergreenfleet.com, NTSB, WSDOT news.', '#pragma once',
     'struct Vessel { const char* name; const char* cls; int16_t built, rebuilt; const char* builder; int16_t cars, people, len, kn; const char* meaning; const char* facts[3]; };',
     'static const Vessel VESSELS[] = {']
for n, cl, b, rb, bl, ca, pe, le, kn, me, fa in V:
    L.append('  {%s, %s, %d, %d, %s, %d, %d, %d, %d, %s, {%s}},' % (cs(n), cs(cl), b, rb, cs(bl), ca, pe, le, kn, cs(me), ', '.join(cs(f) for f in fa)))
L += ['};', 'static const int NVESSELS = %d;' % len(V)]
open('ferry_display/vessels.h', 'w').write('\n'.join(L) + '\n')
print('vessels:', len(V))
