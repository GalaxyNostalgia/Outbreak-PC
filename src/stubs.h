#ifndef STUBS_H
#define STUBS_H

/* Called by the generated stubs (build/gen/stubs.c) for game functions that
   aren't decompiled yet. Prints the name and stops, or (--keep-going) goes on without it, returning 0. */
void pc_unimplemented(const char *name);

#endif
