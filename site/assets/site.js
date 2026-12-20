(() => {
  const year = document.querySelector("[data-year]");
  if (year) year.textContent = String(new Date().getFullYear());

  const toggle = document.querySelector(".menu-toggle");
  const nav = document.querySelector("#site-nav");
  if (toggle && nav) {
    toggle.addEventListener("click", () => {
      const open = toggle.getAttribute("aria-expanded") !== "true";
      toggle.setAttribute("aria-expanded", String(open));
      nav.classList.toggle("is-open", open);
    });
  }

  const releaseHeading = document.querySelector("#release-heading");
  const releaseMessage = document.querySelector("#release-message");
  const releaseList = document.querySelector("#release-list");
  if (!releaseHeading || !releaseMessage || !releaseList) return;

  const endpoint = "https://api.github.com/repos/Reaccionador2Jeje/FChicken/releases";
  const escapeHTML = (value) => String(value).replace(/[&<>"']/g, (char) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  })[char]);

  fetch(endpoint, { headers: { Accept: "application/vnd.github+json" } })
    .then((response) => {
      if (!response.ok) throw new Error("Release feed unavailable");
      return response.json();
    })
    .then((releases) => {
      const published = releases.filter((release) => !release.draft);
      if (!published.length) {
        releaseHeading.textContent = "No public releases yet.";
        releaseMessage.textContent = "FChicken is still in active development. Official ISO downloads will appear here when a release is published.";
        return;
      }
      releaseHeading.textContent = published.length === 1 ? "Latest release" : published.length + " published releases";
      releaseMessage.textContent = "Release information is loaded directly from the official GitHub repository.";
      releaseList.innerHTML = published.map((release) => {
        const assets = (release.assets || []).map((asset) =>
          '<a href="' + escapeHTML(asset.browser_download_url) + '">' +
          escapeHTML(asset.name) + ' · ' + (asset.size / 1048576).toFixed(1) + ' MB</a>'
        ).join("");
        const notes = release.body ? escapeHTML(release.body).replace(/\r?\n/g, "<br>") : "No release notes provided.";
        return '<article class="release-card"><div class="edition-top"><span class="pill">' +
          (release.prerelease ? "Pre-release" : "Stable release") + '</span><time class="small muted">' +
          new Date(release.published_at).toLocaleDateString() + '</time></div><h3>' +
          escapeHTML(release.name || release.tag_name) + '</h3><p>' + notes + '</p><div class="release-assets">' +
          (assets || '<span class="muted small">No downloadable assets attached.</span>') +
          '</div></article>';
      }).join("");
    })
    .catch(() => {
      releaseHeading.textContent = "Release feed could not be loaded.";
      releaseMessage.textContent = "You can still inspect tags, source code and build artifacts on GitHub.";
      releaseList.innerHTML = '<a class="button button-quiet" href="https://github.com/Reaccionador2Jeje/FChicken/releases">Open GitHub Releases ↗</a>';
    });
})();
