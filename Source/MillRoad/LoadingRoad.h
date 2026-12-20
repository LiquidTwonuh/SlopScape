#pragma once

// Scope to the synchronous world build. A failed map load must also return
// control to the viewport so the error message can be shown.
class FLoadingRoad final {
public:
 FLoadingRoad();
 ~FLoadingRoad();
 FLoadingRoad(const FLoadingRoad&) = delete;
 FLoadingRoad& operator=(const FLoadingRoad&) = delete;
private:
 class IGameMoviePlayer* Player = nullptr;
};
