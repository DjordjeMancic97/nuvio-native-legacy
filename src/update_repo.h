#ifndef NV_UPDATE_REPO_H
#define NV_UPDATE_REPO_H

/* Keep the release lookup and both asset URL checks on the same repository. */
#ifdef NV_WEBOS
#define NV_UPDATE_REPO "DjordjeMancic97/nuvio-native-legacy"
#else
#define NV_UPDATE_REPO "iqui27/nuvio-native-legacy"
#endif
#define NV_RELEASES "https://github.com/" NV_UPDATE_REPO "/releases"
#define NV_RELEASE_ASSETS NV_RELEASES "/download/"
#define NV_RELEASE_API "https://api.github.com/repos/" NV_UPDATE_REPO "/releases/latest"
#endif
