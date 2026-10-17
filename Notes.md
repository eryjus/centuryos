# Notes

This note is going to be used while I am traveling.  It will be used to keep track of things so that I can update Redmine properly when I get back.

## #803

This change as caused instability.  A global lock count should be used to check the proper time to enable the lock stack.

I believe the solution here will be to add a "turn on lock tracking" into the Late CPU Init function.


### #806 Add a name to `Spinlock_t` for debugging

This feature will be used for dumping the lock when there is something wrong.




