# Plan (written before implementation)

## Pathway: B, original project.

**Starting state**: I have finished the Assignment 8 lab (array max-heap with buildRoomHeap and takeBusiest). This project is new code that reuses the heap idea and adds new features. Nothing else exists yet.

**Problem and user:** A campus help desk dispatcher sees request counts change all morning. They need to ask "which room should I send staff to next?" while counts go up and down, rooms close, and new rooms appear. A plain heap can only take the top; it cannot change a room that is in the middle of it without scanning.
