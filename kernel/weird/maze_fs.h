#ifndef MAZE_FS_H
#define MAZE_FS_H

void maze_fs_render(void);
void maze_fs_move(int dx, int dy);
void maze_fs_reset(void);
void maze_fs_set_viewport(int ox, int oy, int w, int h);
void maze_fs_click_at(int mx, int my);

#endif
