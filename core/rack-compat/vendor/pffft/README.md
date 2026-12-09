# PFFFT (vendored)

Julien Pommier's "pretty fast FFT", the two files VCV Rack's `dep/pffft` holds (Rack at the commit in `../fetch.sh`, pffft `74d7261`), with the
FFTPACK licence in each file's header (a BSD-like licence: keep the notices, no endorsement). Rack's own source for it was on a Bitbucket
workspace that has since been deactivated, so a clean build (CI) could not fetch it: it is kept here. Used by Rack's `Noise` module (gray noise).
