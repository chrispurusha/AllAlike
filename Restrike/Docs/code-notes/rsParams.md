# rsParams.c

## 1. Ids and defaults
A pad's parameters are at `pad * RS_STRIDE`, with room for more, and those for all pads from `RS_GLOBAL_BASE`. New ones go at the end of
their list. The first kit's places and chokes are the defaults, so a new copy and that kit are the same.
