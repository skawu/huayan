"""Check current-state sync in dry-run mode."""
import argparse, json
from datetime import datetime, timezone

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--output", choices=["json", "text"], default="json")
    parser.add_argument("--dry-run", action="store_true", default=True)

    args = parser.parse_args()
    result = {"tool":"sync_current_state","repo":args.repo,"generated_at":datetime.now(timezone.utc).isoformat(),"dry_run":getattr(args,"dry_run",True),"status":"skeleton","message":"No destructive operation was performed."}
    result["current_state_doc"]="docs/00-project/current-state.md"
    print(json.dumps(result, ensure_ascii=False, indent=2) if args.output == "json" else result["message"])

if __name__ == "__main__":
    main()
