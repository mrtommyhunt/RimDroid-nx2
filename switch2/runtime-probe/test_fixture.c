// SPDX-License-Identifier: GPL-3.0-or-later
#include "source/fixture.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    size_t offset=0;
    assert(fixture_resolve(expected_fixture,sizeof(expected_fixture),&offset) && offset==0x100);
    assert(!fixture_resolve(expected_fixture,sizeof(expected_fixture)-1,&offset));
    unsigned char changed[sizeof(expected_fixture)];
    for (size_t i=0;i<sizeof(changed);++i) {
        memcpy(changed,expected_fixture,sizeof(changed)); changed[i]^=1;
        assert(!fixture_resolve(changed,sizeof(changed),&offset));
    }
    puts("Fixture accepted; truncated and every single-byte mutation rejected.");
}
