#undef NDEBUG
#include "../src/common/UpdateManifest.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define HASH "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"

static void test_hash(void) {
    char hash[SHA256_TEXT_LENGTH + 1];
    Sha256_HashData("", 0, hash);
    assert(strcmp(hash, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);
    Sha256_HashData("abc", 3, hash);
    assert(strcmp(hash, HASH) == 0);
    Sha256_HashData("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, hash);
    assert(strcmp(hash, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") == 0);
    char *million = malloc(1000000);
    assert(million != NULL);
    memset(million, 'a', 1000000);
    Sha256_HashData(million, 1000000, hash);
    free(million);
    assert(strcmp(hash, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0") == 0);
    assert(!Sha256_HashFile("no such file", hash));
}

int main(void) {
    test_hash();
    UpdateManifest manifest;
    assert(UpdateManifest_Parse(
        &manifest, "build 42\r\nlinux-x64 " HASH " a.tar.gz\r\nmacos-arm64 " HASH " b-1.tar.gz\r\n", "macos-arm64"));
    assert(manifest.build == 42 && strcmp(manifest.hash, HASH) == 0 && strcmp(manifest.file, "b-1.tar.gz") == 0);
    assert(!UpdateManifest_Parse(&manifest, "build 42\nlinux-x64 " HASH " a.tar.gz\n", "windows-x64"));
    assert(!UpdateManifest_Parse(&manifest, "linux-x64 " HASH " a.tar.gz\n", "linux-x64"));
    assert(!UpdateManifest_Parse(&manifest, "build -3\nlinux-x64 " HASH " a.tar.gz\n", "linux-x64"));
    assert(!UpdateManifest_Parse(&manifest, "build 42\nlinux-x64 " HASH "0 a.tar.gz\n", "linux-x64"));
    assert(!UpdateManifest_Parse(&manifest, "build 42\nlinux-x64 " HASH " ../a.tar.gz\n", "linux-x64"));
    assert(!UpdateManifest_Parse(&manifest, "build 42\nlinux-x64 " HASH " -a\n", "linux-x64"));
    assert(!UpdateManifest_Parse(&manifest, "<html>Not found</html>", "linux-x64"));
    assert(!UpdateManifest_Parse(&manifest, "", ""));
    return 0;
}
