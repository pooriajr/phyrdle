# Curated targets

The complete, authoritative list is [curated_targets.txt](curated_targets.txt).
It contains unique, alphabetically sorted words. Every word has
five distinct letters and is an accepted guess.

This is an explicit assistant familiarity review for a general adult
English-speaking audience. It is not a population recognition survey, and it
does not claim that a measured percentage of people knows every word.

## Review standard

The intended reaction to a difficult answer is recognition: a player can see
why it was a fair word to solve. The pool includes everyday vocabulary and
recognizable written English, so targets can be challenging without requiring
a specialist dictionary.

The review considered the full distinct-letter candidate pool from both the
conservative and broader supplied dictionaries. A first pass selected familiar
words and rejected narrow technical terms, archaic words, opaque regionalisms,
fragments, and unnatural or uncommon forms. A second pass reconsidered
borderline choices and added familiar replacements. A final pass removed
additional weak targets, including `cloys` and the mechanical verb `trued`.

A later familiarity review removed 53 words, including `owlet`, from the
original 2,000 approvals. The list has no fixed quota.

The record [curation_exclusions.tsv](curation_exclusions.tsv) contains
explicit exclusions and their editorial reason categories. Most unselected
words from the larger guess dictionary remain guesses without needing an
individual exclusion record. An approval is always required to become a target.

## Choices retained deliberately

- Keep the reveal comfortable for a mixed audience. Avoid sexual references,
  insults, graphic bodily functions, and reminders of trauma, bereavement,
  or serious illness. A neutral word can stay when its everyday meaning is
  clear, even if it also has a slang use. Avoid brand names as targets.
- Skip forms that feel like padding a shorter word to five letters, such as
  `wider`, `giver`, `untag`, and `dimly`. Keep familiar standalone meanings
  such as `baker` for the occupation and `later` for time.
- Skip routine past-tense forms ending in `-ed`, including `cawed`, `faxed`,
  and `pored`. Retain familiar standalone adjectives like `tired` and `bored`,
  nouns like `moped`, and base words like `shred`.
- Skip third-person verb forms such as `dines`, `doxes`, and `earns`.
  Keep words like `lives` that also have a familiar independent noun use.
- Regular noun plurals such as `years`, `boxes`, and `cries` are guesses only.
  Familiar irregular plurals such as `fungi`, `women`, `wives`, `lives`, and
  `media` are approved. Irregular status alone does not guarantee approval:
  the unfamiliar `septa`, `phyla`, and `carpi` are excluded.
- Common British and American spellings can both be targets. For example, both
  `fiber` and `fibre` qualify. Only `liter` is a target for the unit of volume. The pool also includes
  familiar forms such as `spelt` and `spilt`.
- Judge borrowed words by how naturally they stand alone in everyday English.
  Keep familiar answers such as `bagel`, `piano`, and `hotel`. Leave expressions
  such as `adios` and more specialized terms such as `pinot`, `bento`, and
  `stein` available as guesses only.
- Exclude slang and highly colloquial answers, including `swole`, `twerk`,
  `tushy`, and `homie`. Keep words with a clear everyday meaning independent
  of a slang sense, such as `joint` and `shade`.
- Be especially selective with adjectives ending in Y. Keep everyday words
  like `salty`, `angry`, and `heavy`. Leave `balmy`, `judgy`, and `junky` as
  guesses only. This preference also applies to familiar but awkward forms.
- Prefer words an adult can recognize outside a particular trade or phrase.
  Keep challenging words like `fjord`, `haiku`, and `prism`. Reserve terms like
  `joist`, `lathe`, and `dowel` for guesses, along with less familiar literary
  words like `demur` and `thrum`.

The previous problem entries `begum`, `burgh`, `canto`, `copra`, `ketch`,
`laird`, `lough`, `quint`, `sager`, `sahib`, `septa`, `synod`, `talus`,
`taxon`, and `rives` are excluded from targets and remain legal guesses.

## Extra dictionary verification

The following words were added to the supplied guess dictionary after review.
All three remain valid guesses. Only the target list determines which can be drawn.

- [spork — Merriam-Webster](https://www.merriam-webster.com/dictionary/spork)
- [swole — Merriam-Webster](https://www.merriam-webster.com/dictionary/swole)
- [Gouda, the cheese noun — Merriam-Webster](https://www.merriam-webster.com/dictionary/Gouda)

The guess dictionary now contains 11,739 words. No previously accepted guess
was removed. The definitions themselves are not copied into this repository.

## Keeping curation stable

`build_answers.py` requires at least one approved target. It validates
spelling, tile compatibility, guess membership, regular-plural status, and
exclusion conflicts. It never fills a gap from Wikipedia or an unreviewed list.
Delete lines from `curated_targets.txt` to remove targets. No replacements are required.

Wikipedia occurrence counts remain available in `answer_ranking.tsv` as an
optional review view. They do not determine target membership. `NA` means the
word was not found in the supplied frequency snapshot; it does not mean the
word is invalid or has zero familiarity.
