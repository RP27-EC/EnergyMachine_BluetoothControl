#ifndef F4_REMOTE_COMMAND_H
#define F4_REMOTE_COMMAND_H

#define all_ring 0  // 不屏蔽环
#define most_ring 1 // 屏蔽 1～3 环
#define few_ring 2  // 屏蔽 1～6 环

void RemoteCommand_UpdateMode(void);
void RemoteCommand_SelectSpeedMode(void);

#endif
