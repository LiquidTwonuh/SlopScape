struct FEnemyMark
{
    TWeakObjectPtr<AActor> Actor;
    float Until=0;
};
FEnemyMark OwnPing,FriendPing;
float PingReady=0;
void TickPing();
void PingEnemy();
int PingTarget(const FEnemyMark& Mark)const;
