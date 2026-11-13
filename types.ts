export interface TNode { id: string; keys: number[]; leaf: boolean; children: TNode[] }
export interface Stats { keys: number; nodes: number; height: number; degree: number; maxKeys: number; valid: boolean }
// One replayable step. Events come from the C++ backend; search steps are built from its returned path.
export interface Step {
  type: string; message: string; nodeId?: string; median?: number; key?: number;
  tree?: TNode | null; trail?: string[]; foundKey?: number;
}
