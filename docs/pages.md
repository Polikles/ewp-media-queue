# Local GitHub Pages preview

The site follows the information order of [EwP Transcripts](https://polikles.github.io/ewp-transcripts/) with Media Queue's own typography, ink and green palette, folder workflow and CLI example. Use the source in [site](../site) and the [site builder](../scripts/build-pages.py). The site can be built independently of the Windows executables.

## Build in WSL

Use Python 3 and `markdown-it-py` in the WSL environment. From the fork root run the following command.

```sh
python3 scripts/build-pages.py
```

Open `dist/pages/index.html` for English or `dist/pages/pl.html` for Polish. Open the two guides and English CLI reference from the navigation. All five pages work locally without a web server. The selector switches the screenshot and the page palette together. Theme choice uses browser session storage when available. The source of the version string is `version.h`. The two JSON dictionaries contain the public copy. Changes to the user guides or images require a rebuild.

The builder stages a fresh directory and validates local links and fragments before replacing its previous output. It includes the logo, font, notices and eight approved illustrations by name. Do not put other files in that generated directory. The source repository and the rest of `dist` may contain material unsuitable for a public website.

## Publication boundary

Only the contents of `dist/pages` are intended for a future [GitHub Pages](https://docs.github.com/en/pages/getting-started-with-github-pages/what-is-github-pages) artifact. Relative links work under a repository subpath. No workflow runs, publishes or uploads that directory. The preview carries no public ZIP link.

Before publication, confirm the repository URL, creator credit, final notices, visibility and release decision. If a binary is approved, replace the development notice in both languages with the real release link, version and verified digest. Recheck responsive layouts, keyboard navigation, both themes, site links and the English and Polish guides. A source push does not authorize distribution of the portable runtime.
