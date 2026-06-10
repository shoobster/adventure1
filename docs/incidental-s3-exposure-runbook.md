# Incidental S3 Exposure — Responsible Handling Runbook

A disciplined, defensible process for what to do **when you have legitimately
and incidentally come across sensitive data in a publicly accessible Amazon S3
bucket** and want to get it closed responsibly.

---

## ⚠️ Read this first

**This runbook is NOT legal advice.** Laws governing access to computer systems
and data (e.g. the US Computer Fraud and Abuse Act, the UK Computer Misuse Act,
the EU GDPR, and many national equivalents) are broad, vary by jurisdiction, and
turn on facts. Good intentions and prompt deletion are **not** a reliable legal
defense. **Consult a qualified computer-crime / privacy lawyer before and during
any disclosure.**

**The lowest-risk path is almost always:** report the URL to AWS abuse, do not
access anything further, and stop. Everything beyond that increases your
exposure — proceed only with legal advice and a clear, defensible reason.

---

## 1. Purpose & scope

### In scope

This document covers the **reactive** case: you encountered exposed data
*without going looking for it* — for example it was:

- linked from a public web page or repository,
- returned in a normal search-engine result,
- sent or shown to you by someone else, or
- otherwise surfaced incidentally during legitimate work.

### Explicitly out of scope (do not do these)

This runbook does **not** describe, and you should **not** perform, any of the
following — they constitute unauthorized access / reconnaissance against parties
who have not authorized you:

- Scanning, crawling, or probing the internet for open buckets.
- Guessing, brute-forcing, or enumerating bucket names or object keys.
- Listing the full contents of a bucket you don't own.
- Mass-downloading, mirroring, or retaining bulk data.
- Any "go and find exposures" activity whatsoever.

If you want to do proactive discovery, the only legitimate routes are: assets you
**own**, assets you have **written authorization** to test, or an **in-scope bug
bounty program**. Those are different activities and are out of scope here.

---

## 2. The decision to act

You are **not obligated** to investigate or attribute an exposure. The more you
interact with someone else's data, the greater your legal and reputational risk.

Before doing anything beyond noting the URL, decide consciously:

1. **Can I just report the URL to AWS and stop?** — Usually yes. This is the
   recommended default and the safest posture.
2. **Is there a compelling reason to do more** (e.g. clear, imminent harm to
   identifiable people)? If so, get legal advice *first*, and keep every
   subsequent action minimal and logged.

If in doubt: stop, log what you already saw, report the URL to AWS, and consult
counsel.

---

## 3. Immediate response (the first five minutes)

The moment you realize you are looking at exposed sensitive data:

- **Stop.** Do not click deeper, do not open more objects, do not download more.
- **Do not enumerate** the bucket or browse its directory listing further than
  what already loaded.
- **Do not share, forward, screenshot-to-social, or republish** anything.
- **Do not alter or delete** anything in the bucket — it isn't yours.
- **Start a contemporaneous log** (see §6) capturing, in UTC:
  - the exact time you arrived,
  - **how** you arrived (the referring page, search query, or message),
  - the URL(s) already in front of you,
  - a one-line description of what makes the data sensitive.

Disconnect from the resource once you have the minimum needed for §3's log.

---

## 4. Data minimization

The governing principle is: **capture the least possible to (a) confirm the data
is genuinely sensitive and (b) attribute it to an owner — and nothing more.**

- Prefer **object metadata** (key names, sizes, timestamps, content types) over
  opening contents.
- If you must confirm sensitivity, look at the **single** item already exposed to
  you — not additional objects.
- **Never** download in bulk, sync, or mirror.
- Retain the **smallest** artifact that proves the issue (often a single redacted
  screenshot or the URL + a hash is enough — see §6).
- Redact or avoid recording the actual sensitive values (names, numbers,
  credentials) wherever the *fact* of exposure is what matters.

When in doubt, record less.

---

## 5. Identifying the owner — non-intrusively

Use **only** what was already in front of you plus **public, external** sources.
Do **not** probe further into the bucket to work out who owns it.

Acceptable, non-intrusive signals:

- A `security.txt` file at the owner's domain
  (`https://<domain>/.well-known/security.txt`, [RFC 9116]) listing a contact.
- Published `security@`, `abuse@`, or privacy contacts on the org's website.
- **WHOIS** / RDAP for an associated domain.
- **Certificate Transparency** logs for an associated domain.
- Public **DNS** records (e.g. a custom domain CNAME'd to the bucket).
- Public references on the web (the page that linked the data, the org's site,
  press, code repositories already public).

If the owner cannot be identified by non-intrusive means, **do not dig further
into the data to find out** — report to AWS (§7) and let them route it. AWS can
contact the account owner; you cannot, and you shouldn't try by mining the data.

---

## 6. Evidence & chain of custody (defensibility)

Keep a minimal, tamper-evident record so you can later demonstrate that you acted
responsibly and minimally. **Retain the process record — not the exposed data.**

Suggested evidence-log schema (see template in the appendix):

| Field | Notes |
|---|---|
| Timestamp (UTC) | Every action, ISO-8601 |
| Actor | Who performed the action |
| Action | What you did (e.g. "viewed URL", "sent AWS report") |
| URL / resource | The specific resource, no embedded secrets |
| Artifact hash | SHA-256 of any retained file, if any |
| Access list | Who has/had access to the record |

Handling rules:

- Store the log and any retained artifact **encrypted** and **access-controlled**.
- Keep retention **minimal** and time-boxed.
- Do **not** store the raw sensitive data alongside the log; if you retained a
  proof artifact, redact it and record its hash.

---

## 7. Reporting

Report **factually and minimally**. Do **not** attach the sensitive data itself
to reports.

### 7a. AWS (do this first; often the only step you need)

- Use AWS's abuse / vulnerability reporting channels (e.g. `abuse@amazonaws.com`
  and the AWS "Report Amazon AWS abuse" / vulnerability-reporting forms).
- Provide: the **bucket URL / ARN**, the **nature** of the exposure (e.g.
  "publicly readable bucket containing what appears to be personal data"), and
  how you incidentally encountered it.
- Do **not** send the data. Reference it; don't transmit it.

### 7b. The owner (only if non-intrusively identifiable)

- Contact via their responsible-disclosure channel (`security.txt`, `security@`).
- Keep it factual and minimal; state what you saw at a high level, that you did
  not retain/copy the data beyond what was necessary, and that you are reporting
  in good faith.
- Allow a **reasonable remediation window**; do **not** publish or threaten to
  publish.
- Use the template in the appendix.

### 7c. National CERT / authorities (where appropriate)

- For large-scale exposure or clear public-interest harm, consider the relevant
  national CERT (e.g. CISA / US-CERT, UK NCSC) or a data-protection authority.
  Take legal advice on mandatory reporting obligations that may apply to you.

---

## 8. Secure destruction

Once the exposure is confirmed closed (or the report exchange is complete):

- **Securely delete every retained copy** of the exposed data and any redacted
  proof artifact, using a method appropriate to the medium (secure-delete tool;
  for cloud/SSD, rely on platform crypto-erase / object deletion).
- **Document the destruction**: *what* was destroyed, *when* (UTC), and *by what
  method* — record this in the evidence log.
- **Distinguish data from record.** Destroy the **exposed data**; **retain the
  process record** — your timeline, the hashes, and your correspondence with AWS
  and the owner — for as long as needed to defend your conduct (take legal advice
  on the retention period).

---

## 9. Quick checklist / decision flow

```
Encountered exposed sensitive data (incidentally, not by hunting)
        │
        ▼
[STOP]  Don't browse deeper, download more, share, or alter
        │
        ▼
[LOG]   Record UTC time, how you arrived, URL, why it's sensitive
        │
        ▼
[DECIDE] Can I just report the URL to AWS and stop?  ──► YES → report & stop
        │ (only if compelling reason + legal advice)
        ▼
[MINIMIZE] Capture the least needed to confirm + attribute
        │
        ▼
[IDENTIFY] Owner via public/non-intrusive sources only (or skip)
        │
        ▼
[REPORT]   AWS abuse first; owner via security.txt; CERT if warranted
        │
        ▼
[CONFIRM]  Wait for remediation / acknowledgement
        │
        ▼
[DESTROY]  Securely delete retained data; document destruction
        │
        ▼
[RETAIN]   Keep the process record (timeline, hashes, correspondence)
```

---

## 10. Why owners should detect this themselves (context)

This runbook is reactive by necessity: the robust fix is for bucket owners to
prevent and self-detect exposure. Point owners at these native controls when you
disclose — none require any third party to access their data:

- **S3 Block Public Access** — account/bucket-level switches; on by default for
  new buckets since April 2023.
- **IAM Access Analyzer** — flags buckets shared externally/publicly.
- **AWS Trusted Advisor** — open-permissions check.
- **Amazon Macie** — owner-enabled sensitive-data discovery/classification within
  *their own* account.

Note the pattern: even AWS inspects only *configuration*, never customer
*content*, without authorization. That same boundary is why proactively hunting
and opening other people's buckets is off-limits — the lawful work is the
owner's, or yours only with authorization.

---

## Appendix A — AWS abuse report template

```
To: abuse@amazonaws.com  (and/or the AWS abuse web form)
Subject: Publicly accessible S3 bucket exposing apparent sensitive data

Hello AWS Trust & Safety,

While [briefly: how you incidentally encountered it — e.g. "following a public
link" / "a normal web search"], I found an S3 resource that appears to be
publicly readable and to contain sensitive data:

- Resource: <bucket URL / ARN>
- Observed: <high-level description, e.g. "files that appear to contain personal
  data"; do NOT include the data itself>
- Encountered: <UTC timestamp> via <referrer/search>

I have not enumerated, copied in bulk, or altered the contents, and I am
reporting this in good faith so the account owner can secure it. Please route to
the owner. I am happy to provide further non-sensitive detail on request.

Regards,
<name / contact>
```

## Appendix B — Owner notification template

```
Subject: Responsible disclosure — possible public exposure of your S3 data

Hello,

I'm contacting you in good faith via your published security contact. I believe
a storage resource associated with your organization may be publicly accessible
and may contain sensitive data:

- Resource: <bucket URL / domain hint>
- How I came across it: <incidental route>
- Date/time (UTC): <timestamp>

I did not copy the data in bulk or alter anything, and I have also notified AWS.
I'm not publishing anything and am giving you reasonable time to remediate. AWS's
S3 Block Public Access and IAM Access Analyzer can help confirm and close the
exposure.

Please confirm receipt and let me know once it's resolved so I can securely
delete the minimal record I retained.

Regards,
<name / contact>
```

## Appendix C — Evidence log template

```
# Incidental S3 exposure — evidence log
# All times UTC, ISO-8601. Store encrypted & access-controlled. No raw secrets.

| Timestamp           | Actor   | Action                  | URL/Resource        | Artifact SHA-256 | Access list |
|---------------------|---------|-------------------------|---------------------|------------------|-------------|
| 2026-01-01T12:00:00Z| <you>   | Viewed linked object    | s3://.../file       | <hash or n/a>    | <you>       |
| 2026-01-01T12:05:00Z| <you>   | Sent AWS abuse report   | abuse@amazonaws.com | n/a              | <you>       |
| ...                 | ...     | ...                     | ...                 | ...              | ...         |
| <when>              | <you>   | Securely destroyed data | <what/method>       | n/a              | <you>       |
```

---

*References: [RFC 9116 — A File Format to Aid in Security Vulnerability Disclosure](https://www.rfc-editor.org/rfc/rfc9116);
AWS abuse reporting; AWS S3 Block Public Access; AWS IAM Access Analyzer; Amazon Macie.*

[RFC 9116]: https://www.rfc-editor.org/rfc/rfc9116
