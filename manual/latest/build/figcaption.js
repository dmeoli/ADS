// Show the caption of each figure on the site. A figure of the Markdown is
// `![Figure N.M. caption](../figures/x.svg){#fig-N-M}`: Pandoc makes it a
// LaTeX figure with that caption, while MkDocs leaves the caption only in
// the alt text of the image. On the site the id goes to an empty span,
// followed by the image of the light scheme and by that of the dark one
// [see hooks.py], each in the link of the lightbox: here the two go in a
// <figure>, which takes the id, with the alt text as its <figcaption>,
// before katex-init.js (loaded after this file) typesets the math in it.
document$.subscribe(() => {
  document.querySelectorAll('span[id^="fig-"]').forEach((span) => {
    const box = span.nextElementSibling;
    const img = box && (box.matches("img") ? box : box.querySelector("img"));
    if (!img) return;
    const fig = document.createElement("figure");
    fig.id = span.id;
    const cap = document.createElement("figcaption");
    // the text of the alt, with \textit{x} out of the math set as x in
    // italics, as LaTeX sets it in the PDF
    const alt = img.getAttribute("alt") || "";
    alt.split(/(\\\(.*?\\\))/).forEach((part, i) => {
      if (i % 2) { cap.append(part); return; }
      part.split(/\\textit\{([^{}]*)\}/).forEach((t, j) => {
        if (j % 2) {
          const em = document.createElement("em");
          em.textContent = t;
          cap.append(em);
        } else {
          cap.append(t);
        }
      });
    });
    const dark = box.nextElementSibling;
    span.replaceWith(fig);
    fig.appendChild(box);
    if (dark && (dark.matches('img[src$="#only-dark"]') ||
                 dark.querySelector('img[src$="#only-dark"]'))) {
      fig.appendChild(dark);
    }
    fig.appendChild(cap);
  });
});
