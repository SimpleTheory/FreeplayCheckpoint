# Portable C++17 tests

The tests compile without the Windows BakkesMod SDK. From the repository root on a machine with a C++17 compiler:

```sh
g++ -std=c++17 -Wall -Wextra -Werror tests/ring_test.cpp -o ring_test && ./ring_test
g++ -std=c++17 -Wall -Wextra -Werror tests/timeline_test.cpp -o timeline_test && ./timeline_test
g++ -std=c++17 -Wall -Wextra -Werror -I. tests/protocol_test.cpp -o protocol_test && ./protocol_test
```

These tests do not substitute for building and testing the plugin in Rocket League.

```sh
g++ -std=c++17 -Wall -Wextra -Werror -I. tests/dodge_sidecar_test.cpp -o dodge_sidecar_test && ./dodge_sidecar_test
```
