# Greeting note session

Hand this file to an AI session whose only job is to rewrite the Home greeting and the word of the day. The lists are compiled into the firmware. They are not loaded from the network.

## Where to edit

`esp32/src/ui/screens/work_desk.cpp`, near the top:

- `dailyWords` is the Filipino list.
- `englishWords` is the English list. It must stay the same length. `static_assert` enforces that.
- `greetings` is the hello line. Its length is independent.

Leave `firstWordDay` at `20788` (2026-12-01). Leave the rotation math alone. Do not rename Vince. Do not add a beep.

## What a day shows

The paired PC's local date picks the row. Day 0 is 2026-12-01.

Each word index lasts two days. The even day shows the Filipino row. The next day shows the English row at the same index. Then the next index begins. After the last pair, it starts over.

The greeting changes every calendar day, on its own cycle. The screen draws `Hello, Vince` from `greeting.text`, and the language name under it.

## Fit on the round screen

One line each. The labels clip with an ellipsis. Use plain ASCII. Montserrat does not draw ñ, accents, or emoji.

| Field | Limit | Example |
| --- | --- | --- |
| Hello word | 8 letters, no comma | `Kumusta` |
| Language name | 16 letters | `Filipino` |
| Headword | 14 letters | `Perspicacious` |
| Meaning | 28 letters, one clause | `Quick to understand` |
| Pronunciation | 22 letters | `sah-LAH-maht` |

The full greeting line, including `, Vince`, has a 33-character buffer. A hello longer than 8 letters crowds the top of the circle.

Pronunciation uses hyphens between syllables. The stressed syllable is in capitals. Filipino stress follows [Diksiyonaryo.ph](https://diksiyonaryo.ph/). English stress follows a learner dictionary such as Cambridge. Put the source URL in the commit message, not on the screen.

## What to write

Keep the current rows unless the owner asks for a replacement. When adding a pair, append one Filipino row and one English row.

Filipino rows are everyday Tagalog a person would say at home: a greeting, a place, weather, or a feeling. The meaning is the short English gloss.

English rows are precise advanced words, not slang and not a joke. The meaning is a plain definition, not a sample sentence.

Greetings are a single hello from a named language. Do not repeat a language already in the list. Do not use a religious phrase as the only hello from that language if a neutral hello exists.

No emails, account names, Wi-Fi names, or passwords. The only personal name on this screen is Vince.

## Deliver

Replace only the three arrays. Keep `struct DailyWord` and `struct Greeting` as they are. Build is not required for the word lists, but the file must still compile: matching array lengths, and every string a literal.

Commit subject: `Refresh the home greeting and daily words`. The body names what changed and cites the dictionary used for any new pronunciation.
