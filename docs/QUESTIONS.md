# The questions

For the assistant. This is the talk you have with the person before and during a fitting. Its answers go into
`port/ANSWERS.md`, in their own words, with the date.

## How to ask

- **One question at a time.** Wait for the answer before the next.
- **Homework first.** Each question below says what to find out yourself before asking. Never ask what the
  firmware's own files can tell you.
- **Give your recommendation** and the reason in one sentence. "Yes, do that" must be an easy answer.
- **Offer two to four choices** where there are choices, the one you recommend first.
- **Plain words.** If the honest answer needs a number, give the number and say what it means for the learner.
- **A question already answered** in `port/ANSWERS.md` or `LOCAL.md` is not asked again.
- **If they do not know,** say what you would pick and why, and go on. Write down that it was your pick.

## Before the fitting starts

**1. Which firmware, and which version of it?**
*Homework:* none. *Then, at once:* find its repository, its license, its latest release and how it is built. Stop
and say so if there is no source, or if the license does not allow changing and sharing it.
*Recommend:* the latest full release, not a beta, unless they are sure.

**2. Who are the lessons for?**
A kid with a parent beside them, an adult beginner, someone who knows grooveboxes but not this one, yourself?
*Why:* it sets the words, the pace and how much is explained. *Write down:* the answer as given, without a name or an
age.

**3. What should a learner be able to do at the end?**
Three to five things, in their words ("make a beat", "save a song", "design a sound").
*Homework:* read the firmware's manual first, so you can offer a list to pick from.
*Why:* it decides which pages the lessons visit, and so which words the fit needs at level 3.

**4. Do you have an FM-1 to try this on, and what does it run today?**
*Why:* nothing counts as working until it ran on a real FM-1. *Then ask:* is there a backup of it? If not, the first
job on the FM-1 is the backup (`docs/FITTING.md`, "On the real FM-1"). *Write the facts into `LOCAL.md`,* not into
the repository. *Then ask when* they want the first trial on it: as soon as a card shows, or after more works on the
simulated FM-1. Fewer installs is a fair wish: group what is tried into each one.

**5. May I set up the tools to build this firmware on your computer?**
*Homework:* read the firmware's build notes; say exactly what would be installed, where, and how big it is. Keep
tools inside the repository's folder where that is possible, not installed on the system.
*Recommend:* yes if the build notes are clear. If the tools cannot be had, say so now: without a build there is no
fitting.

## After the firmware builds unchanged

**6. What should be left out to make room?**
This one has its own guide: `docs/ROOM.md`. Ask it only after measuring. If there is room already, say so and skip
it.

**7. Where do the lessons live on the FM-1?**
*Homework:* find how the firmware stores what a person sends it (samples, files, presets), how big each place is, and
what the person loses if lessons take one. *Ask:* "The lessons can take sample slot 8. You could then load seven
samples of your own, not eight. Is that all right?"

**8. How far should the first version go?**
*Recommend:* level 1 with one small lesson working on the real FM-1, then the rest (`docs/DESIGN.md`, "Three
levels"). Say what each level adds in terms of what a lesson can do.

**9. What is it called, and what does the start screen say?**
The fitted firmware's name, and the words of the card a learner sees first ("Ready for a lesson?" / "Just play").
*Keep:* the firmware's own name and credit on the start screen and the install page.

## Before the lessons

**10. New lessons, or lessons brought from somewhere?**
If brought (Teachie Beachie's, for one): which, and may their words change where the firmware differs?

**11. What music do the lessons use?**
One song written for the lessons, the firmware's own demo, or the learner's own? One song for a whole course makes
the lessons easy to check.
*Rule:* the assistant teaches; it does not compose the person's music for them unless asked.

**12. What may a lesson do to the learner's own music?**
*Homework:* find where the firmware keeps a person's work (a working loop, sections, projects), what a lesson's setup
would replace, and what survives switching off. *Ask:* may a lesson replace it, with a warning on the start card and
the install page, or must it be kept? *Say* what keeping it would cost. A firmware with one song on the device and
no projects has nowhere else to put it.

**13. How will it be shared?**
Private, or public with an install page? Who answers when someone reports a problem?
*Say:* a public page needs the license named and the source reachable.

## The shape of `port/ANSWERS.md`

```markdown
# The answers

## 1. The firmware
2026-12-08. "SLOOP 2.8.5, the last full release."
Found: isod89/sloop-fm1, tag v2.8.5, GPL-3.0-only, builds with ./build.sh.

## 2. Who the lessons are for
2026-12-08. "A kid, with a parent typing."
```

One heading per question, the date, their words in quotation marks, then what you found or did because of it. When an
answer changes, add the new one under the old with its date. Do not erase the old.
