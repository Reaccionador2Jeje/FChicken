# FChicken official website

Static website authored with plain HTML, CSS and vanilla JavaScript. No frontend framework or build step is required.

## Local preview

From the repository root:

~~~sh
python3 -m http.server 8000 --directory site
~~~

Open http://localhost:8000.

## Pages

- `index.html`: project overview.
- `editions.html`: planned FChicken editions.
- `downloads.html`: live GitHub Releases feed.
- `kernel.html`: kernel overview and architecture status.
- `documentation.html`: source and developer links.

## Downloads

The downloads page reads the public GitHub Releases API. It does not invent ISO links or display CI artifacts as stable releases. A published release and its attached assets appear automatically.

## Deployment

The GitHub Actions workflow at `.github/workflows/deploy-pages.yml` deploys the `site/` directory to GitHub Pages when changes reach `main`. In repository settings, set Pages build and deployment source to **GitHub Actions**.
