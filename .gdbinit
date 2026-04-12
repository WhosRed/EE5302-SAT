# Pretty Print functions for debugging.
  
define solver-state
  printf "Decision level: %d\n", decision_level
  printf "Trail size: %d\n", trail.size()
  printf "Trail_lvl size: %d\n", trail_lvl.size()
  printf "Unassigned vars: %d\n", uvars.size()
  printf "Prop head: %d\n", prop_head
end

define print-trail
  set $i = 0
  while $i < trail.size()
      set $lit = trail[$i]
      printf "trail[%d]: lit %d (var %d, sign %d)\n", $i, $lit.x, $lit.x >> 1, $lit.x & 1
      set $i = $i + 1
  end
end

define print-assigns
  set $i = 0
  while $i < assign.size()
      if assign[$i] != 0
          printf "var %d = %d\n", $i, assign[$i]
      end
      set $i = $i + 1
  end
end

