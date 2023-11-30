#include "dot.h"

#define DOT_HEADER "digraph {\n"
#define DOT_NODE_STYLE_TEMPLATE "  node [shape=Mrecord, style=filled, fillcolor=%s, fontname=courier];\n"
#define DOT_TIMELINE_START_TEMPLATE "  \"timeline\" [label=\"{ Timeline | num-future-timesteps: %u | future-durations: ["
#define DOT_TIMELINE_END_TEMLATE "] }\"];\n"
#define DOT_PLANT_START_TEMPLATE "  \"plant_%s\" [label=\"{ Plant %s | min-powers: ["
#define DOT_PLANT_MIDDLE_TEMPLATE "] | max-powers: ["
#define DOT_PLANT_END_TEMPLATE "] }\"];\n"
#define DOT_ZONE_START_TEMPLATE "  \"zone_%s\" [label=\"{ Zone %s | expected-demands: ["
#define DOT_ZONE_END_TEMLATE "] }\"];\n"
#define DOT_ARC_LINK_ZONE_TEMPLATE "  \"link_%s\" -> \"zone_%s\";\n"
#define DOT_ARC_ZONE_LINK_TEMPLATE "  \"zone_%s\" -> \"link_%s\";\n"
#define DOT_ARC_PLANT_ZONE_TEMPLATE "  \"plant_%s\" -> \"zone_%s\";\n"
#define DOT_FOOTER "}\n"

void dot_print_scenario(const struct Scenario* scenario) {
  printf(DOT_HEADER);
  // Timeline
  printf(DOT_NODE_STYLE_TEMPLATE, "bisque");
  const struct Timeline* timeline = &scenario->timeline;
  printf(DOT_TIMELINE_START_TEMPLATE, timeline->num_future_timesteps);
  for (int t = 0; t < timeline->num_future_timesteps; ++t) {
    if (t > 0)
      printf(", ");
    printf("%d", timeline->future_durations[t]);
  }
  printf(DOT_TIMELINE_END_TEMLATE);
  // Links
  for (int l = 0; l < scenario->num_links; ++l) {
    printf(DOT_NODE_STYLE_TEMPLATE, "orange");
    printf("  \"link_%s\" [label=\"{ Link %s }\"];",
           scenario->links[l].id,
           scenario->links[l].id);
  }
  // Plants
  printf(DOT_NODE_STYLE_TEMPLATE, "palegreen");
  for (int p = 0; p < scenario->num_plants; ++p) {
    const char* id = scenario->plants[p].id;
    printf(DOT_PLANT_START_TEMPLATE, id, id);
    for (int t = 0; t < timeline->num_future_timesteps; ++t) {
      if (t > 0)
        printf(", ");
      printf("%g", scenario->plants[p].min_powers[t]);
    }
    printf(DOT_PLANT_MIDDLE_TEMPLATE);
    for (int t = 0; t < timeline->num_future_timesteps; ++t) {
      if (t > 0)
        printf(", ");
      printf("%g", scenario->plants[p].max_powers[t]);
    }
    printf(DOT_PLANT_END_TEMPLATE);
  }
  // Zones
  printf(DOT_NODE_STYLE_TEMPLATE, "salmon");
  for (int z = 0; z < scenario->num_zones; ++z) {
    const char* id = scenario->zones[z].id;
    printf(DOT_ZONE_START_TEMPLATE, id, id);
    for (int t = 0; t < timeline->num_future_timesteps; ++t) {
      if (t > 0)
        printf(", ");
      printf("%g", scenario->zones[z].expected_demands[t]);
    }
    printf(DOT_ZONE_END_TEMLATE);
  }
  // Relation link/zone
  for (int l = 0; l < scenario->num_links; ++l) {
    printf(DOT_ARC_ZONE_LINK_TEMPLATE,
           scenario->links[l].source->id,
           scenario->links[l].id);
    printf(DOT_ARC_LINK_ZONE_TEMPLATE,
           scenario->links[l].id,
           scenario->links[l].target->id);
  }
  // Relation plant/zone
  if (scenario->num_plants > 0)
    puts("  edge [arrowhead=odiamond]");
  for (int p = 0; p < scenario->num_plants; ++p)
    printf(DOT_ARC_PLANT_ZONE_TEMPLATE,
           scenario->plants[p].id,
           scenario->plants[p].zone->id);
  printf(DOT_FOOTER);
}
