# RCCService verification with Jenkins

The root `Jenkinsfile` runs Release verification concurrently on Linux and Windows.
Each agent builds its checkout, runs the entire CTest suite, installs the files, and
smoke-tests the executable extracted from its ZIP or TAR.GZ. Jenkins displays the
CTest results and archives each passing platform's package and SHA-256 checksum.
The pipeline retains up to 20 build records and artifacts from up to 10 builds.

## Set up automatic verification

1. Use a Jenkins controller with Pipeline, Git, and JUnit. For a GitHub
   repository with pull request discovery, install GitHub Branch Source.
2. Register Linux and Windows agents with labels `rcc-linux` and `rcc-windows`.
   Install Git, CMake 3.25 or later, and a C++23 toolchain on both. For example,
   use GCC 14 and Make on Linux, and Visual Studio 2022 Build Tools with the
   Desktop development with C++ workload and a Windows SDK on Windows.
   Use x64 agents to match the existing release platforms. Make the tools
   available to the Jenkins agent account. Both agents need access to the pinned
   Luau dependency fetched from GitHub during configuration.
3. Create a Multibranch Pipeline using this repository as the branch source and
   `Jenkinsfile` as the script path. For a private repository, configure Jenkins
   checkout credentials with access to the repository. Enable discovery of the
   branches and pull requests you want to verify. Run pull requests only from
   contributors whose code you trust on these agents.
4. Enable automatic branch indexing through your SCM webhook or configure
   periodic indexing in Jenkins. Run an initial scan and check for successful
   Linux and Windows stages, a test report, and both packages in the build artifacts.

To use Jenkins as a GitHub merge gate, give the GitHub Branch Source credential
permission to publish commit statuses. After Jenkins reports a status on a pull
request, select that status as a required check in the repository's branch rules.

## Run the same checks locally

```sh
cmake -P ci/verify.cmake
```

Run this from the repository root. The script reuses the `build-ci/` CMake cache
and replaces earlier reports and packages. Use separate checkouts for simultaneous
runs. Remove `build-ci/` if you switch toolchains or CMake generators.

Any failed command, including an empty CTest suite, exits with an error. The
package is published to `build-ci/dist/` after the extracted binary passes
`--version`, `--self-test`, and `--check-config`. On Linux, you can verify a
downloaded package by placing its checksum file beside it and running
`sha256sum -c rccservice-linux.tar.gz.sha256` from that directory.
