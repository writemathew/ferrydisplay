# "Little Things": a stock calendar of gentle daily suggestions (Mat, 2026-12-08).
# One regular item every day (14 regulars, each every two weeks) plus an occasional one every other day
# (36 occasionals, each every 72 days), so every day has one or two.
# Writes out/little-things.ics (to import into any calendar app) and ferry_display/nudges_ics.h (the same file,
# embedded in the firmware; the display reads it with its normal iCal parser). Run from the repo root.
import datetime, os

START = datetime.date(2026, 12, 9)
# (title <= 35 characters: the display keeps 35, description: shown in calendar apps)
REGULAR = [
    ("Drink a glass of water", "Then carry on."),
    ("Have a cup of coffee. Sit down.", "Sitting is the important part."),
    ("Meditate for five minutes", "Or stare at a wall with intent. Same thing."),
    ("Say no to one thing", "Politely. Or not. It's your no."),
    ("Say yes to one thing", "A small one counts."),
    ("Watch cute animal reels. Earned.", "Animals doing animal things. Five minutes, maybe seven."),
    ("Stretch like a cat", "Slowly, with no explanation."),
    ("Step outside before noon", "Weather is optional."),
    ("Another glass of water", "You knew this was coming."),
    ("Text someone you like", "No reason needed."),
    ("Eat something green", "Not a gummy bear."),
    ("Leave one dish in the sink", "It will be fine."),
    ("Look at the water for a minute", "Ferry optional."),
    ("Go to bed ten minutes early", "The internet will still be there."),
]
OCCASIONAL = [
    ("Work on a non-problematic accent", "Pirate is fine. Scottish is risky."),
    ("Problematic accent? Keep it in.", "If you must work on one, keep it to yourself."),
    ("Hum something badly", "Nobody is listening. Probably."),
    ("Wave at a ferry", "They can't see you. Wave anyway."),
    ("Learn one bird by its call", "Crows don't count. Everyone knows crows."),
    ("Put your phone in another room", "It'll miss you more than you miss it."),
    ("Wear the good socks", "What are you saving them for?"),
    ("Buy yourself flowers", "Or pick some. Ask first."),
    ("Write a two-line letter", "Paper, stamp, the whole thing."),
    ("Take the long way home", "Unless it's raining sideways."),
    ("Stay in the car for one more song", "The driveway can wait."),
    ("Clean one small thing", "One. Then stop."),
    ("Read a page of a real book", "Paper. The kind that doesn't ping."),
    ("Compliment a stranger's dog", "The dog will tell the owner."),
    ("Make the bed. Badly is fine.", "It still counts."),
    ("Cook the thing you keep saving", "The recipe has waited long enough."),
    ("Look up at the clouds", "Name one. Out loud is optional."),
    ("Take a nap. No explaining.", "Twenty minutes. Or a bit more."),
    ("Return one borrowed thing", "They've probably forgotten. Return it anyway."),
    ("Find out what that tree is", "You walk past it every day."),
    ("Eat lunch away from a screen", "Your lunch deserves your attention."),
    ("Throw one thing out", "Just one. Not the good socks."),
    ("Ask someone a real question", "Not about the weather."),
    ("Listen to a whole album", "In order, like it's 1997."),
    ("Stand in the rain on purpose", "Briefly. You live here, you're used to it."),
    ("Draw something, badly", "Badly is the point."),
    ("Put clean sheets on the bed", "Future you says thanks."),
    ("Let someone else pick", "Dinner, the movie, the route."),
    ("Do nothing for ten minutes", "Nothing nothing. Not scrolling."),
    ("Plan nothing for Saturday", "Guard it."),
    ("Write down three good things", "Small ones count. Coffee counts."),
    ("Say thank you twice today", "Mean it once. Mean it twice."),
    ("Go near some water. Any water.", "A puddle in a pinch."),
    ("Laugh at your own joke", "Someone has to."),
    ("Forgive one small thing", "Start with the parking."),
    ("Open a window for five minutes", "Let the house breathe."),
]
assert len(REGULAR) == 14 and len(OCCASIONAL) == 36
for t, d in REGULAR + OCCASIONAL: assert len(t) <= 35, t

def esc(s): return s.replace('\\', '\\\\').replace(',', '\\,').replace(';', '\\;')
L = ['BEGIN:VCALENDAR', 'VERSION:2.0', 'PRODID:-//Next Boat//Little Things//EN', 'CALSCALE:GREGORIAN',
     'X-WR-CALNAME:Little Things', 'X-WR-CALDESC:One or two small suggestions a day.']
stamp = '20261208T000000Z'
def ev(uid, day, title, desc, rule):
    L.extend(['BEGIN:VEVENT', 'UID:%s@nextboat' % uid, 'DTSTAMP:' + stamp, 'DTSTART;VALUE=DATE:' + day.strftime('%Y%m%d'),
              'DTEND;VALUE=DATE:' + (day + datetime.timedelta(days=1)).strftime('%Y%m%d'), 'SUMMARY:' + esc(title),
              'DESCRIPTION:' + esc(desc), 'RRULE:' + rule, 'TRANSP:TRANSPARENT', 'END:VEVENT'])
for k, (t, d) in enumerate(REGULAR):                    # one a day, each every 14 days
    ev('reg%02d' % k, START + datetime.timedelta(days=k), t, d, 'FREQ=DAILY;INTERVAL=14')
for k, (t, d) in enumerate(OCCASIONAL):                 # every other day, each every 72 days
    ev('occ%02d' % k, START + datetime.timedelta(days=2 * k + 1), t, d, 'FREQ=DAILY;INTERVAL=72')
L.append('END:VCALENDAR')
ics = '\r\n'.join(L) + '\r\n'
os.makedirs('out', exist_ok=True)
open('out/little-things.ics', 'w', newline='').write(ics)
h = ['// Generated by tools/gennudges.py: the "Little Things" stock calendar (one or two suggestions a day), embedded',
     '// so the display can show it without a link. Same content as out/little-things.ics. Switch: phone settings.',
     '#pragma once', 'static const char NUDGES_ICS[] =']
h += ['  "%s\\n"' % l.replace('\\', '\\\\').replace('"', '\\"') for l in L]
h[-1] += ';'
open('ferry_display/nudges_ics.h', 'w').write('\n'.join(h) + '\n')
print('little things: %d events, %d bytes' % (len(REGULAR) + len(OCCASIONAL), len(ics)))
