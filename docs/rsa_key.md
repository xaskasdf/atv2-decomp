# The RSA key

The executable carries a 512-bit RSA key with its private half in `g_key_modulus` and `g_key_exponent`, 128 bytes at
0x414430. The public exponent is 17. The key file is kept out of the source tree.

Both [release builds](../README.md#release-builds) contain the private half of the key they use. Anyone who downloads
`SCUS_972.11` gets the key shared by the original discs. Anyone who downloads `own_key.elf` gets the key generated for
that build. Use a separate key for a private group and keep your executable within the group.

## Two builds

```sh
make key              # once: takes the key out of your own config/SCUS_972.11, into inputs/rsa_key.bin
make                  # the original's key: build/SCUS_972.11, identical to the original

make KEY=generated    # a new key, made the first time: build/own_key/SCUS_972.11
make KEY=path/to.bin  # a key file which you already have
```

A build with another key is not the original, by design. It is compared all the same: every function must match, and the build
fails if any byte outside those 128 differs.

`tools/rsa_key.py generate` takes the primes from the system's generator for secrets, and otherwise makes the key as the
library's own `rsaMakeKeys` does. It then signs and checks 2000 random messages with the library's code, because that
arithmetic gives wrong remainders for some rare numbers. This needs a C compiler for your machine (`sudo apt install gcc`).
`tools/rsa_key.py check FILE` repeats the test. The files in `inputs/` are ignored by git: do not publish them.

## What the key is for

This is read from the code. It has not been tried with a server or between two consoles.

The key signs one message: the request to be let into a server, `BuildConnect` in `sdk/scert/rt/rt_net.c`. When the connection
is encrypted, the console signs a hash of the first four bytes of the session key which the server gave it. The message also
has the number 10284 (`keysGetVersion`), by which a server can choose the public half. Without encryption the field is zeros.
Nothing else in the executable uses the key.

So the private half is the same in every copy of the game, and the other half belongs to the servers. It says "this is the
game", not who the player is.

The keys with which consoles encrypt are others. The game makes a pair when it opens the network (`PSXNetwork_RpcBuffer`,
`cryptMakeKeys`) and sends the public half to the server and to the other players.

## What another key changes

| | |
| --- | --- |
| Two players with different keys | Nothing. No console receives or checks this signature: `cryptVerifySession` is there, but nothing calls it. |
| A player with a new key and one with the original game | The same: nothing. |
| A server which checks the signature | It refuses the player, unless it knows the new modulus. |
| A server which does not check it | Nothing. |

We do not know which of the two the original servers were. A server which you run can check your key: its modulus is the first
64 bytes of the key file, the lowest byte first.

Players do not need the same key to play with each other. If a server of yours checks it, let everybody build with the same
file: one person runs `python3 tools/rsa_key.py generate group.bin` and gives it to the others, who run
`make KEY=group.bin`. Whoever has the file can sign as the game, so share it only within the group.
