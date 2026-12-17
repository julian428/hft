package decision_path_pkg;
  typedef enum logic [1:0] {
    UNKNOWN  = 2'b00,
    FAST = 2'b01,
    SLOW  = 2'b10,
    DROP  = 2'b11
  } dpath_t;
endpackage
