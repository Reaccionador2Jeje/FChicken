# FChicken official website

Static bilingual website built with plain HTML5, CSS3 and vanilla JavaScript. No frontend framework, package manager or build step is required.

## Local preview

From the repository root:

~~~sh
python3 -m http.server 8000 --directory site
~~~

Open http://localhost:8000.

## Pages

- index.html: project overview.
- editions.html: six planned system profiles, with Classic as the first desktop target.
- downloads.html: live GitHub Releases feed; only published releases and attached assets are shown.
- kernel.html: kernel architecture and current development status.
- documentation.html: source, build, CI and contributor links.

## Language

The language switch in the navigation changes between English and Spanish. The selection is stored in the browser and restored on later visits. The site defaults to the browser language when no selection has been saved.

## Visual design

The visual identity uses a retro-computing direction: pixel-terminal motifs, scanlines, grid paper, a compact monospace interface and a navy / lime / orange palette. It remains responsive and respects reduced-motion preferences.

## Validation

Run the dependency-free static checks:

~~~sh
python3 site/scripts/validate.py
node --check site/assets/site.js
~~~

The validator checks HTML pages, local links, assets and translation-key coverage. GitHub Actions runs these checks before publishing.

## Downloads and release integrity

The downloads page reads the public GitHub Releases API. It does not invent ISO links or display CI artifacts as stable releases. A published release and its attached assets appear automatically.

## Deployment

The GitHub Actions workflow at .github/workflows/deploy-pages.yml validates the site before deploying the site/ directory to GitHub Pages. Set the repository's Pages source to **GitHub Actions** in Settings → Pages.
