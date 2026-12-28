# Local GitHub Pages preview

The site follows the information order of [EwP Transcripts](https://polikles.github.io/ewp-transcripts/) with Media Queue's own typography, ink and green palette, folder workflow and CLI example. Use the source in [site](../site) and the [site builder](../scripts/build-pages.py). The site can be built independently of the Windows executables.

## Build in WSL

Use Python 3 and `markdown-it-py` in the WSL environment. From the fork root run the following command.

```sh
python3 scripts/build-pages.py
```

Open `dist/pages/index.html` for English or `dist/pages/pl.html` for Polish. Open the two guides and English CLI reference from the navigation. All five pages work locally without a web server. The selector switches the screenshot and the page palette together. Theme choice and the reading position for a language switch use tab-local session storage when available. The homepage sizes each translated block against both languages. The two guides use matching chapter order and the CLI page remains English. The source of the version string is `version.h`. The two JSON dictionaries contain the public copy. Changes to the user guides or images require a rebuild.

The builder stages a fresh directory and validates local links and fragments before replacing its previous output. It includes the logo, font, notices and eight approved illustrations by name. Do not put other files in that generated directory. The source repository and the rest of `dist` may contain material unsuitable for a public website.

For a local test, first [build App + 7-Zip](build.md#local-portable-test-archive), then run `python3 -B scripts/build-pages.py --local-package`. Both homepages and both guides link to the same adjacent versioned ZIP in `dist`. Expand the digest on either homepage to compare its SHA-256. The ZIP stays outside the site. Never deploy a preview generated with this flag. The default build links to Releases.

## Publication boundary

Only the contents of `dist/pages` are intended for a future [GitHub Pages](https://docs.github.com/en/pages/getting-started-with-github-pages/what-is-github-pages) artifact. Relative links work under a repository subpath. No workflow runs, publishes or uploads that directory. The default build has no local ZIP links.

The [application repository](https://github.com/Polikles/ewp-media-queue) hosts the fork. The README, guides, About box and default site use this repository address. Confirm the name-only Cyryl credit and notices when updating the site. After the binary release, check the asset URL and digest against the reviewed App + 7-Zip file. Use that single download for both first use and upgrades in the README, both guides and both setup sections. Run a fresh default build and complete the final Pages review before deciding whether to deploy. Recheck responsive layouts, keyboard navigation, both themes, site links and the English and Polish guides. A source push does not authorize distribution of the portable runtime.
