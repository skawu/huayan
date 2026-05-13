"""Prepare an audit record in dry-run mode."""
import argparse, json
from datetime import datetime, timezone

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--output", choices=["json", "text"], default="json")
    parser.add_argument("--dry-run", action="store_true", default=True)
    parser.add_argument("--audit-id", default="dry-run-audit")
    args = parser.parse_args()
    result = {"tool":"write_audit_record","repo":args.repo,"generated_at":datetime.now(timezone.utc).isoformat(),"dry_run":getattr(args,"dry_run",True),"status":"skeleton","message":"No destructive operation was performed."}
    result["audit_id"]=args.audit_id
    print(json.dumps(result, ensure_ascii=False, indent=2) if args.output == "json" else result["message"])

if __name__ == "__main__":
    main()
