# Configuration file for the Sphinx documentation builder.
#
# For the full list of built-in configuration values, see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

project = 'Multiplayer Social Framework'
copyright = '2026, Guillem Alqueza Mayench'
author = 'Guillem Alqueza Mayench'
release = '0.3.0'

# -- General configuration ---------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#general-configuration

extensions = [
    'breathe',
    'sphinx_sitemap',
]

language = 'en'
templates_path = ['_templates']
exclude_patterns = []

# -- Sitemap / Canonical configuration ---------------------------------------

html_baseurl = 'https://guillemalqueza.github.io/Multiplayer-Social-Framework/'
sitemap_url_scheme = '{link}'
sitemap_excludes = [
    'search.html',
    'genindex.html',
    'py-modindex.html',
]

# -- Options for HTML output -------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#options-for-html-output

html_theme = 'furo'
html_title = 'Multiplayer Social Framework'
html_static_path = ['_static']

breathe_projects = {
    "MSF": "../doxygen/xml"
}
breathe_default_project = "MSF"
