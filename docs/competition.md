# AVoice — Competition and Open-Source Resource Report

**AshersPrograms | Research date: 2026-12-14**

## Executive summary

AAC (Augmentative and Alternative Communication) helps people communicate through pictures, text, gestures or synthesized speech. This report separates software licensing from the licensing of pictures, recordings and voice models. AVoice's exact license has not been supplied; BSD-2-Clause is used as a conditional comparison, not as a confirmed project license.

| Project | Software or content license | Commercial reuse |
|---|---|---|
| ARASAAC | CC BY-NC-SA for catalog media; software licenses not established | No, without separate permission |
| Cboard | GPL-3.0; mixed media licenses | Code yes; media depends on source |
| AsTeRICS AAC | AGPL-3.0; repository non-code CC BY-SA 4.0 | Yes, subject to obligations |
| Public AAC | MIT, according to official site | Code yes; assets require review |
| OptiKey | GPL-3.0 | Code yes |
| Mulberry Symbols | CC BY-SA 4.0 | Yes, with attribution and share-alike |
| OpenSymbols | Mixed asset licenses | Per asset |

## 1. ARASAAC / Aula Abierta

**Identity and staff.** ARASAAC is the Aragonese Center for Augmentative and Alternative Communication, a Spanish government initiative rather than an independent commercial company. Aula Abierta means Open Classroom. No exact corporate slogan was verified. Its [official terms page](https://arasaac.org/terms-of-use) provides a logo download and explains trademark and signage requirements. Named contributor: Sergio Palao, pictogram author. A current leadership roster was not verified.

**Mission and origins.** The project has developed communication resources since 2007. The Open Classroom arose during the 2016–2017 academic year in response to demand for training among families, educators and institutions in Spain and Latin America. Its distinguishing strength is the combination of a pictogram catalog and practical educational guidance.

**Cash funding.** The Government of Aragon funds the project through its education department, identified in the Open Classroom history as the Department of Education, Culture and Sport. Exact funding amounts and current budget allocations were not established.

**Licensing.** The catalog's pictograms, images, voiceovers and videos are CC BY-NC-SA. This is restricted open-licensed content, not unrestricted open source or free cultural content. Commercial use requires separate written authorization. Attribution must identify Sergio Palao, ARASAAC, the Government of Aragon and the license. Adapted media must retain the applicable share-alike license. Public GitHub repositories exist, but their individual software licenses and the classroom website source license were not verified. Public visibility alone does not establish open-source status. Do not bundle these resources into a commercially distributed AVoice product without permission.

**Website and source directory**

- [Open Classroom](https://aulaabierta.arasaac.org/) — educational materials and training.
- [About the Open Classroom](https://aulaabierta.arasaac.org/en/about) — history, purpose and public funding.
- [ARASAAC main portal](https://arasaac.org/) — communication resources and pictogram catalog.
- [Terms and logo](https://arasaac.org/terms-of-use) — authoritative media restrictions and attribution instructions.
- [GitHub organization](https://github.com/Arasaac) — public software repositories, including API projects; verify licenses individually before copying.

## 2. Cboard

**Identity and staff.** Cboard is an AAC application maintained by Assistive Technology LLC and contributors, as identified in its repository. Its GitHub organization describes a free and open-source web communication board. UNICEF's associated initiative uses the slogan “For every child, a voice”; this is not necessarily Cboard's corporate motto. Branding is visible on the [official homepage](https://www.cboard.io/en/) and [GitHub organization](https://github.com/cboard-org); a separately licensed logo download was not verified. The [team page](https://www.cboard.io/en/team/) identifies Martín Bedouret (co-founder and CEO), Shay Cojocaru (co-founder and technical advisor), Katrina Cohen Cosentino (outreach), Tomi Van Morlegan and Rodrigo Sánchez (senior developers), Héctor Costa (AI specialist), and Agus Las Peñas (full-stack developer).

**Mission and origins.** The repository began in 2016 and the public launch occurred in 2018. The founders sought affordable communication technology for children and adults with speech difficulties. Bedouret's ALS diagnosis informed his work. Its strengths include customizable symbol boards, speech synthesis, multilingual support, offline operation and switch access across several platforms.

**Cash funding.** Cboard's history confirms investment from the UNICEF Innovation Fund in 2017. The exact award amount was not verified. The repository also solicits backers and sponsors; these are funding channels, not evidence of specific cash receipts. European pilots and technical service providers should not be classified as cash investors without further evidence.

**Licensing.** The application and backend are GPL-3.0. Mulberry images are CC BY-SA 4.0; ARASAAC images are CC BY-NC-SA 4.0. Global Symbols is another listed source, but its individual sets need separate review. Speech is generated using platform speech synthesis; this does not establish a freely redistributable recording or voice-model collection. GPL code can be sold, but distributing a combined derivative generally requires GPL licensing and corresponding source. BSD-2-Clause code can be incorporated into GPLv3 software, but the combined derivative cannot be distributed solely under BSD-2-Clause. Independently implemented features are a different matter.

**Website and source directory**

- [Official homepage](https://www.cboard.io/en/) — product introduction.
- [Live application](https://app.cboard.io/) — evaluate the communication workflow.
- [History](https://www.cboard.io/en/history/) — founding, investment and deployment milestones.
- [Team](https://www.cboard.io/en/team/) — staff and founders.
- [GitHub organization](https://github.com/cboard-org) — project repositories.
- [Application source and license](https://github.com/cboard-org/cboard) — frontend, contribution instructions and media credits.
- [Backend source](https://github.com/cboard-org/cboard-api) — server-side persistence and API.
- [UNICEF source fork](https://github.com/unicef/VentureFund-cboard) — historical independent reference to the funded project.
- [Inter-American Development Bank profile](https://knowledge.iadb.org/en/open-knowledge/code-development/open-source-solution/cboard) — institutional description and deployment context; not evidence of cash funding.

## 3. AsTeRICS AAC (AsTeRICS Grid)

**Identity:** Accessible grid-based communication and control software. Branding is available on its [application website](https://grid.asterics.eu/). Formal slogan, current leadership and cash funders were not established in this review.

**Mission:** Provides configurable communication interfaces for different access needs, including switches, eye gaze and touch. Supports offline use, optional encrypted synchronization, multimedia and smart-home controls. This is a particularly relevant Linux-compatible competitor.

**Funding:** Not verified.

**Licensing:** AGPL-3.0 source; repository documentation and non-code content CC BY-SA 4.0. External symbol libraries retain their own terms. AGPL adds a network-source obligation for modified versions used interactively over a network. It is not a drop-in BSD-only code source.

- [Application](https://grid.asterics.eu/) — stable web application.
- [Source and license](https://github.com/asterics/AsTeRICS-AAC) — implementation, features and development instructions.

## 4. Public AAC

**Identity:** The official website uses the slogan “AAC for everyone.” Branding appears on its [homepage](https://www.publicaac.org/). Staff and founding history were not verified.

**Mission:** Local-first, offline communication with no mandatory account, subscription or connection. Supports ordinary Open Board Format files and optional encrypted synchronization. Particularly relevant to AVoice's offline and portable-board design.

**Funding:** Not verified.

**Licensing:** The official site states MIT for software. MIT and BSD-2-Clause are generally compatible, with notices retained. The repository URL and asset licenses were not independently established; treat code reuse as pending verification.

- [Official website](https://www.publicaac.org/) — application access, design principles and license statement.

## 5. OptiKey

**Identity:** Eye-controlled computer access and speech software. Branding is visible on its [official website](https://www.optikey.org/). Leadership and founding history were not verified.

**Mission:** Provides communication and computer interaction for people with limited physical movement. It is Windows-oriented, but useful as an accessibility design reference.

**Funding:** Cash funding not established. Its repository identifies SignPath as providing code-signing support; this is not necessarily cash funding.

**Licensing:** GPL-3.0 source; individual assets not audited.

- [Official website](https://www.optikey.org/) — project information.
- [GitHub](https://github.com/Optikey/Optikey/) — code, releases, contributors and sponsors.

## 6. Mulberry Symbols — recommended image source

**Identity:** AAC pictograms maintained under Steve Lee's name. Branding and collection information are available on the [official site](https://mulberrysymbols.org/). A corporate leadership structure and formal slogan were not verified.

**Mission:** Reusable scalable SVG communication symbols, including vocabulary appropriate for adults. SVG can be converted to PNG for Qt applications without loss of quality during scaling.

**Funding:** Not verified.

**Licensing:** CC BY-SA 4.0. Commercial applications are permitted, with attribution and share-alike for adapted images. Keep the artwork license separate from AVoice's code license. The project emphasizes continued free availability of the symbols themselves. No speech recording collection was established.

- [Official site](https://mulberrysymbols.org/) — collection and branding.
- [GitHub](https://github.com/mulberrysymbols/mulberry-symbols) — SVG files and releases.
- [License and attribution guidance](https://github.com/mulberrysymbols/mulberry-symbols/blob/master/docs/README.md) — reuse conditions.

Suggested attribution: Mulberry Symbols by Steve Lee, CC BY-SA 4.0, https://mulberrysymbols.org/.

## 7. OpenSymbols / OpenAAC

**Identity:** A searchable communication-symbol aggregator associated with OpenAAC. Its [homepage](https://www.opensymbols.org/) displays its branding and describes its purpose. Current staff and cash funders were not verified.

**Mission:** Reduce reliance on proprietary picture libraries by making multiple collections discoverable through a common interface and API.

**Funding:** Not verified.

**Licensing:** Mixed. The catalog includes commercial-friendly and noncommercial-only resources, as well as sources with varying terms. The aggregator's software license was not established. Do not assume a search result is safe to redistribute merely because it appears here.

- [OpenSymbols](https://www.opensymbols.org/) — search and API information.
- [OpenAAC symbol directory](https://www.openaac.org/symbols.html) — overview of picture libraries.
- [OpenAAC application directory](https://www.openaac.org/aac.html) — additional open-source AAC projects.

## Additional candidates (not fully audited)

The OpenAAC directory identifies PiCom, pasco, Otsimo AAC, Leeloo AAC and The Open Voice Factory as further candidates. Their current repositories, exact licenses, leadership and funding were not independently verified, so they are not classified as approved reuse sources. See https://www.openaac.org/aac.html for connecting project links. CoughDrop also publishes an [open-source statement and media credits](https://app.mycoughdrop.com/about), but its exact current code license was not established here. Its special permissions for some noncommercial assets do not automatically transfer to AVoice.

## Sound and speech strategy

- [eSpeak NG](https://github.com/espeak-ng/espeak-ng) — open-source speech synthesizer, principally GPLv3; useful for offline Linux speech. Review the selected version and component notices.
- [Piper](https://github.com/OHF-Voice/piper1-gpl) — candidate for natural-sounding local speech. The maintained engine is GPL-licensed; check each voice model separately before redistribution. The older MIT implementation and newer GPL implementation must not be confused.
- User-recorded speech — obtain permission from the speaker or appropriate guardian; avoid uploading identifiable child recordings by default.
- Generated speech — verify the engine, voice model and output terms separately. A speech engine license does not automatically license all voice models or generated recordings.

For MX Linux, an initial offline prototype could invoke `espeak-ng -w output.wav 'I am thirsty'` as a separate executable. Installing a separately packaged GPL tool does not by itself require an independently written application to adopt GPL, although integration details matter.

## License policy for AVoice

| License | Commercial use | Recommended handling |
|---|---|---|
| BSD-2-Clause / MIT | Yes | Retain notices; suitable for permissive code |
| GPL-3.0 | Yes | Combined derivative distribution generally requires GPL and source |
| AGPL-3.0 | Yes | GPL-like obligations plus modified network-service source requirement |
| CC0 | Yes | Check provenance and noncopyright rights |
| CC BY | Yes | Attribute creator, license and modifications as applicable |
| CC BY-SA | Yes | Keep adapted artwork under applicable share-alike terms |
| CC BY-NC / BY-NC-SA | No, absent permission | Exclude from commercial asset packs |

References: [Open Source Definition](https://opensource.org/osd), [Creative Commons licenses](https://creativecommons.org/share-your-work/cclicenses/), [GNU GPL FAQ](https://www.gnu.org/licenses/gpl-faq.html).

Suggested structure: separate `LICENSE` for code, `ASSET-LICENSES.md` for media, and an asset manifest recording source URL, author, license, version, changes and permission evidence. Debian packages should also carry appropriate copyright notices in `/usr/share/doc/avoice/copyright`. Keep original recordings and third-party packs separately identifiable. Do not copy competitors' logos into AVoice merely because their software is open source.

## Concerns and verification gaps

- AVoice's actual license must be confirmed before a definitive compatibility determination.
- No exhaustive source-code or asset-file audit was performed. Repository license declarations are not proof that every included file is cleared.
- ARASAAC is not classified as fully closed source: it provides restricted media and public repositories, but neither the entire site nor unrestricted asset reuse is established. It is retained here because its explicitly licensed resources are directly relevant to the question.
- Direct logo-file URLs, complete leadership rosters, exact cash amounts and full funding histories were not verified for every project. Branding page links are provided instead of guessed image URLs.
- The additional-candidate directory is not an exhaustive count of the worldwide AAC market. Only verified or explicitly stated license classifications appear in the main comparison.
- Public AAC's MIT statement and Piper's engine classification should be checked against the exact release before integration. No reusable audio library was confirmed for Cboard.
- This is a preliminary licensing and competition review, not legal clearance. Review current terms and obtain written permission where needed.

## Final synopsis

Cboard and AsTeRICS are strong functional references for AVoice, while Mulberry is the strongest verified commercial-friendly AAC artwork source in this review. ARASAAC offers useful pictures and voiceovers but its noncommercial terms make it unsuitable for unrestricted commercial redistribution without separate authorization. AVoice can differentiate itself through a native Linux interface, local recordings, simple editing, offline communication, portable boards and transparent asset licensing. Independently developed permissive code, separately licensed artwork and carefully selected offline speech tools offer a practical route toward a sustainable open-source project.

---

# Supplemental report — Openly licensed sound libraries

**Research date: 2026-12-14 | GitHub-first, GitLab-second research**

## Scope

Search targets included teachers, special education administrators, speech therapists, universities, collegiate projects and independent developers. The objective was actual prerecorded speech for AAC, not merely open-source speech synthesis software. Software licenses do not automatically cover audio assets.

## 1. Govorko

University-developed communication tool for children with disabilities, associated with Ss. Cyril and Methodius University of Skopje, Faculty of Electrical Engineering and Information Technologies, North Macedonia. Software: AGPLv3; recorded audio and drawings: CC BY-SA 4.0. Commercial reuse and modification of recordings are permitted subject to attribution and share-alike conditions. Spoken language and vocabulary coverage remain to be checked.

Researchers and contributors identified in the earlier research: Marija Grozdanovska, Valerija Mladenovikj, Gjorgji Smilevski, Stefan Janev, Marija Velinovska Velkovska, Maja Trajchova and Branislav Gerazov. Supported by Open the Windows and tested with Kreativa Istok. Research paper: *Towards a free software-based communication tool for children with disabilities*, TELFOR 2020.

- [GitLab repository](https://gitlab.com/govorko/govorko)
- [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

## 2. Google Speech Commands

Version 0.01 contains 64,727 approximately one-second English WAV recordings, licensed CC BY 4.0. Useful for yes, no, up, down, left, right, on, off, stop, go and numbers zero through nine. Multiple speakers are available; not a complete sentence library.

- [GitHub documentation](https://github.com/MMNPython/SpeechData)
- [Original audio archive](http://download.tensorflow.org/data/speech_commands_v0.01.tar.gz)
- [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)

## 3. TalkTiles

GitHub user Kvoth215 identifies as a BCIT teacher in Pennsylvania. The MIT-licensed application offers 25 vocabulary packs and community contributions covering routines, food, school, emergencies, friendship, emotions and self-advocacy. No explicit prerecorded audio license was established. Potential collaboration contact, not an approved audio source.

- [GitHub](https://github.com/Kvoth215/TalkTiles)
- [Application](https://kvoth215.github.io/TalkTiles/)

## 4. Lingua Libre

Volunteer-recorded words and expressions distributed through Wikimedia Commons. Earlier research identified the following English recordings used by a third-party application; counts are not necessarily the contributors' complete catalogs.

| Contributor | Recordings | License |
|---|---:|---|
| Wodencafe | 2,113 | CC0 |
| Dvortygirl | 939 | CC BY-SA 3.0 |
| Grendelkhan | 868 | CC0 |
| Arlo Barnes | 371 | CC0 |
| Total | 4,291 | Mixed |

- [Lingua Libre](https://lingualibre.org/)
- [Wikimedia Commons](https://commons.wikimedia.org/)
- [Contributor and licensing information](https://lexcellent.app/data-sources/recordings)
- [CC0](https://creativecommons.org/publicdomain/zero/1.0/)

Verify each recording's file-page license. CC0 subsets are particularly promising for AVoice.

## 5. Shtooka Project

Association Shtooka provides educational human-recorded words and expressions. Archives cover 18 languages in FLAC and OGG, with collection-specific Creative Commons licenses. An English recording by Judith Franck from 2009 identifies CC BY 3.0 US and Association Shtooka as copyright holder. Check each collection's README before redistribution.

- [Example recording: People.ogg](https://commons.wikimedia.org/wiki/File:En-uk-people.ogg)
- [Download vocabulary collections](https://fsi-languages.yojik.eu/audiocollections/audiocollections.html)

## 6. Tatoeba

Community-recorded complete sentences. Earlier research identified rul (AKA Them), 3,644 English recordings under CC BY 4.0, and AliceB, six English recordings listed as public domain. Individual recordings have different licenses; some prohibit commercial use or external redistribution.

Example phrases to search for (not individually verified): I am hungry; I need help; I want to go outside; I am thirsty; I need to use the bathroom; I love you.

- [GitHub](https://github.com/Tatoeba/tatoeba2)
- [Website](https://tatoeba.org/)
- [Audio contributor lists](https://tatoeba.org/en/sentences_lists/index/audio)
- [Downloads](https://tatoeba.org/en/downloads)
- [Terms](https://tatoeba.org/en/terms_of_use)
- [Contributor rul](https://tatoeba.org/user/profile/rul)

MP3 URL pattern: `https://audio.tatoeba.org/sentences/eng/ID.mp3`. A Bash or PHP-CLI importer could filter metadata by license before downloading.

## 7. MLCommons — Multilingual Spoken Words

Research corpus: 23.4 million recordings, 50 languages, over 340,000 keywords and over 6,000 hours. CC BY 4.0; download conditions also prohibit attempting to identify speakers. Earlier reported download sizes: English 32.45 GB, German 17.95 GB, French 12.44 GB, Catalan 11.18 GB. Review word boundaries and audio quality before AAC use.

- [Official dataset and downloads](https://mlcommons.org/datasets/multilingual-spoken-words/)

## 8. BBC / University of Illinois — Revised Speech in Noise 2

WAV speech research corpus, CC BY 4.0. BBC rerecorded material with permission from the University of Illinois, Department of Speech and Hearing Science. Some recordings contain background noise and may be unsuitable for AAC.

- [GitHub](https://github.com/bbc/r2spin)
- [Audio downloads](http://data.bbcarp.org.uk/r2spin/)

## 9. Trevor L. Davis — Mandarin audio utilities

Independent developer assembled educational recordings. Three included Shtooka collections permit commercial reuse; others have noncommercial restrictions. Detailed licensing documentation is a useful model for AVoice.

- [GitHub](https://github.com/trevorld/mandarin_audio_utilities)
- [Audio licensing documentation](https://github.com/trevorld/mandarin_audio_utilities/blob/master/cc_README.rst)

## Recommended sources and licensing policy

| Priority | Source | Use | License |
|---:|---|---|---|
| 1 | Lingua Libre | Words | CC0 subset |
| 2 | Shtooka | Educational vocabulary | Collection-specific |
| 3 | Tatoeba | Sentences | Contributor-specific |
| 4 | MLCommons | Multilingual vocabulary | CC BY 4.0 |
| 5 | Google Speech Commands | Basic commands | CC BY 4.0 |
| 6 | Govorko | Children's communication | CC BY-SA 4.0 |
| 7 | BBC R2SPIN | Sentences | CC BY 4.0 |

Prefer CC0 and verified public domain; accept CC BY with attribution and CC BY-SA with separate asset licensing and applicable share-alike obligations. Exclude noncommercial and unspecified licenses; avoid no-derivatives licenses because audio editing may require permission.

## Proposed AshersPrograms repository

`AVoice-SoundLibrary` could accept contributions from teachers, parents, therapists and university students under agreed licenses.

```text
AVoice-SoundLibrary/
├── README.md
├── LICENSE
├── CONTRIBUTING.md
├── ATTRIBUTION.md
├── catalog.json
├── licenses/
├── en_US/
│   ├── Basic/
│   ├── Communication/
│   ├── Education/
│   ├── Emergency/
│   ├── Emotions/
│   ├── Food/
│   ├── Hygiene/
│   ├── Numbers/
│   └── Activities/
├── en_GB/
├── es_ES/
├── fr_FR/
└── de_DE/
```

Example recording metadata:

```json
{
  "filename": "I_am_hungry.wav",
  "text": "I am hungry",
  "language": "en_US",
  "category": "Communication",
  "author": "",
  "organization": "",
  "license": "CC0-1.0",
  "source_url": "",
  "modified": false
}
```

The example license is illustrative, not a claim about an existing recording. Obtain appropriate contributor permissions, including consent for public redistribution of voices, and preserve provenance.

## Further GitHub and GitLab searches

| Subject | Search |
|---|---|
| Teachers developing AAC | [GitHub](https://github.com/search?q=teacher+AAC&type=repositories) |
| Special education | [GitHub](https://github.com/search?q=special+education+communication&type=repositories) |
| Speech therapists | [GitHub](https://github.com/search?q=speech+therapist+audio&type=repositories) |
| Administrators | [GitHub](https://github.com/search?q=school+administrator+AAC&type=repositories) |
| Universities | [GitHub](https://github.com/search?q=university+AAC+audio&type=repositories) |
| Collegiate projects | [GitHub](https://github.com/search?q=collegiate+speech+audio&type=repositories) |
| Creative Commons audio | [GitHub](https://github.com/search?q=CC0+speech+audio&type=repositories) |
| Recorded vocabulary | [GitHub](https://github.com/search?q=recorded+vocabulary&type=repositories) |
| AAC soundboards | [GitHub](https://github.com/search?q=AAC+soundboard&type=repositories) |
| Govorko derivatives | [GitHub](https://github.com/search?q=Govorko&type=repositories) |
| Shtooka derivatives | [GitHub](https://github.com/search?q=Shtooka&type=repositories) |
| GitLab projects | [GitLab](https://gitlab.com/explore/projects) |

## Outstanding concerns and synopsis

The earlier research found more speech research collections than teacher-created AAC libraries. No comprehensive teacher-created English AAC sound library with explicit open audio licensing was established. Govorko explicitly licenses recordings and drawings. Individual recordings have not been downloaded or auditioned. Searches were publicly indexed, not exhaustive authenticated GitHub/GitLab file searches. Professional qualifications, current counts and individual asset licenses require verification. AVoice's software license remains unconfirmed. Lingua Libre and Tatoeba together are promising foundations for words and sentences, supplemented by original contributions. This supplemental section consolidates the previous research rather than independently re-verifying its findings.
