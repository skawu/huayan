"""Generate a dry-run action plan."""
import argparse, json
from datetime import datetime, timezone

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--output", choices=["json", "text"], default="json")
    parser.add_argument("--dry-run", action="store_true", default=True)
    parser.add_argument("--plan-id", default="dry-run-plan")
    args = parser.parse_args()
    result = {"tool":"generate_action_plan","repo":args.repo,"generated_at":datetime.now(timezone.utc).isoformat(),"dry_run":getattr(args,"dry_run",True),"status":"skeleton","message":"No destructive operation was performed."}
    result["plan_id"]=args.plan_id; result["requires_user_confirmation"]=True
    print(json.dumps(result, ensure_ascii=False, indent=2) if args.output == "json" else result["message"])

if __name__ == "__main__":
    main()
