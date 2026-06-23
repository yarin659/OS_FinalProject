// Milestone 1-2: MAX_VERTICES, MAX_TRAVELERS, NODE_DRAW_RADIUS
// Milestone 3: JUMP_DURATION_MS (300ms לכל יחידת משקל), VERTEX_WAIT_MS (1000ms שהיה בקודקוד)
// קבועי תצורה - ניתן להתאים כדי לשנות גודל גרף, timing ו-rendering
#ifndef OSFINALPROJECT_CONFIG_H
#define OSFINALPROJECT_CONFIG_H

// גודל גרף מקסימלי - גדול מדי ופריסה תהיה צפופה
#define MAX_VERTICES 15

// נוסעים בו-זמניים מקסימליים - גם מגביל מערכי תור
#define MAX_TRAVELERS 100

// כמה גדול לציירור כל עיגול קודקוד על המסך
#define NODE_DRAW_RADIUS 25.f

// כמה זמן לוקח לנוסע לחצות קשת אחת (במילי-שניות)
// זמן חציית קשת = edge_weight * JUMP_DURATION_MS
#define JUMP_DURATION_MS 300.0f

// כמה זמן נוסע מחכה בתוך קודקוד לפני שיצא (במילי-שניות)
// (חל על כל הקודקודים הביניים, לא המקור או היעד)
#define VERTEX_WAIT_MS 1000.0f


#endif //OSFINALPROJECT_CONFIG_H
