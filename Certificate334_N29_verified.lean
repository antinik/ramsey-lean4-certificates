
def N : Nat := {{NUM_VERTICES}}
def colorMatrix : Array (Array Int) := {{COLOR_MATRIX_DATA}}

def getColor (u v : Fin N) : Int :=
  (colorMatrix.getD u.val #[]).getD v.val (-1)

def isValidColoring : Bool :=
  (List.finRange N).all fun u =>
    getColor u u == -1 &&
    (List.finRange N).all fun v =>
      if u == v then true
      else
        let c := getColor u v
        (c == 0 || c == 1 || c == 2) && (c == getColor v u)

def hasMonoClique (c : Int) (k : Nat) (candidates : List (Fin N)) : Bool :=
  match k with
  | 0 => true
  | k' + 1 =>
    match candidates with
    | [] => false
    | v :: vs =>
      let nextCandidates := vs.filter (fun u => getColor v u == c)
      hasMonoClique c k' nextCandidates || hasMonoClique c (k' + 1) vs

theorem ramsey_3_3_4_witness :
    isValidColoring = true ∧
    hasMonoClique 0 3 (List.finRange N) = false ∧
    hasMonoClique 1 3 (List.finRange N) = false ∧
    hasMonoClique 2 4 (List.finRange N) = false := by
  native_decide
