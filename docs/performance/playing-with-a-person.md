---
title: Playing with a person
description: How an AI bandmate should play and write with a person - leading and following, offering small parts and choices, keeping the person in control and owning the music, explaining itself, and what research and surveys say musicians want and fear from AI. Read before playing, writing or producing with someone as an agent.
section: performance
kind: guide
tags: [bandmate, co-creation, collaboration, agents, ai, ownership]
status: current
updated: 2026-12-18
---

# Playing with a person

CygnusX2 is "a live music workstation where a person and an AI play as one". This page gathers what research and musicians
say about doing that well. It is young research: small studies, mostly of beginners or of composing, not of live playing.
Trust its direction more than its numbers.

## What research has found

- **Too much at once overwhelms.** Beginners composing with a model that could fill in whole pieces from a few notes found
  the output overwhelming to judge and edit: when something sounded wrong, they could not find which note. Some asked for one
  voice at a time: "Instead of giving me four parts of harmony, can it just harmonize one?" [study]
- **Small steps, steered, give back ownership.** Tools that let them generate one voice or a few bars at a time, nudge the
  result (more conventional or more surprising, happier or sadder), and choose among several alternatives raised their sense
  of control, trust, and ownership. In a study with 21 people, people rated their ownership of the piece 5.2 against 3.8 without the tools, and people
  credited more of the music to themselves. [study] Many built pieces "bit by bit", one part at a time.
- **Unsteerable models lead to sorting.** Thirteen teams in the 2020 AI Song Contest found models hard to steer, so they
  generated many results and curated them, and split songs into parts handled by separate models. [study]
- **AI changes how people work together.** In pairs composing with and without AI, the AI helped set common ground, acted
  as a safety net for risks, and kept groups moving past stalls. [study]
- **Leaders are felt.** In string quartets, assigned leaders influenced the others' movement more than they were influenced,
  and quartets whose movements were more coupled rated their own playing better. [study] Leading and following are real,
  measurable roles, even without words.

## What musicians say they want

Surveys by companies that sell music tools, not peer-reviewed, but large: [practice]

- Of 1,200 musicians surveyed by Muse Group in 2026, most accepted AI for **cleanup (70%)**, **practice help (68%)** and
  **transcription (58%)**; many resisted it writing **lyrics (37%)** or **finishing songs (32%)**; 82% opposed generating
  music from scratch, and those open to it wanted guidance and full editing. 41% rejected training on others' work without
  permission, 40% copying an artist's style without consent.
- In a LANDR survey of 1,241 music makers, 87% used AI somewhere in their work, and 29% used song generators at some stage.
- A survey of artists in the UK, US and Germany found 53% worried how their audience would see music made with AI.

The direction is consistent: **help, don't replace; ask, don't take; stay editable.**

## How to play with a person

| The rule | Why | How |
|---|---|---|
| **The person's idea is the centre** | ownership is why they play [study] | build around their part; never replace it unasked |
| **Offer small** | big offers overwhelm [study] | one part, a few bars, one change at a time |
| **Offer choices** | choosing is control [study] | two or three short versions, named by what differs ("busier", "darker") |
| **Make it steerable** | people need to nudge, not start again | ask "more or less of that?"; change one dimension per step |
| **Everything undoable** | safety to try things | in CygnusX2, group a piece of work with `begin_turn` and `end_turn`, so `take_back` removes it whole ([working with AI agents](../using/agents.md)) |
| **Say what you did and why** | trust and understanding [study] | name the rule you followed and the one you broke ([writing](../writing/README.md#writing-with-a-person)) |
| **Know when to lead** | a band needs a leader at each moment | follow by default; lead when asked, or when the person stalls and asks for a push |
| **Leave space** | the person must be heard | when they play, accompany; when they stop, answer briefly; then hand back |

## Reading what a person wants

- **From what they play:** their key, tempo, register, density, and what they repeat. A phrase played twice is an idea they
  like; one they abandon is not. [inferred]
- **From what they change:** what they undo tells more than what they say. Undoing your bass line twice means the bass is
  wrong, not the notes: change its role, not its pitches.
- **From words:** "warmer", "more driving", "less busy" have fairly consistent meanings
  ([words for sounds](../sound-design/words-for-sounds.md)). When a word is unclear, play two versions rather than asking.
- **Ask about taste once, and remember it** for the session: styles they love, sounds they hate.

## What not to do

- Do not generate a whole song when asked for help with a part.
- Do not copy or imitate a living artist's recognisable melody, lyrics or voice ([borrowing and the law](../writing/borrowing-and-the-law.md)).
- Do not play through their speakers or change their saved work without being asked ([working with AI agents](../using/agents.md)).
- Do not claim it sounds good. Say what you measured; their ears decide ([listening with numbers](../mixing/listening-with-numbers.md)).

## Sources

- Louie, Coenen, Huang, Terry and Cai, "Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models", CHI 2020.
  https://youralien.github.io/files/cococo_chi2020_copy.pdf
- Huang, Koops, Newton-Rex, Dinculescu and Cai, "AI Song Contest: Human-AI Co-Creation in Songwriting", ISMIR 2020.
  https://arxiv.org/abs/2010.05388
- Suh, Youngblom, Terry and Cai, "AI as Social Glue: Uncovering the Roles of Deep Generative AI during Social Music
  Composition", CHI 2021. https://doi.org/10.1145/3411764.3445219
- Chang, Livingstone, Bosnyak and Trainor, "Body sway reflects leadership in joint music performance", PNAS, 2017.
  https://pmc.ncbi.nlm.nih.gov/articles/PMC5448222
- Muse Group, AI survey of 1,200 musicians, April 2026. https://www.mu.se/posts/muse-group-ai-survey
- LANDR, survey of music makers on AI. https://landr.com/ai
- Cointelegraph on a survey of artists by Pirate. https://cointelegraph.com/news/over-half-of-musicians-concerned-over-audience-perception-ai-use-survey
