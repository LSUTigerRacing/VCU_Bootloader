#ifndef BL_JUMP_H
#define BL_JUMP_H


void JumpToApplication(void);   /* returns only when no valid application is found */
int bootloader_is_app_valid(void);

#endif /* BL_JUMP_H */