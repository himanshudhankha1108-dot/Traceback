#!/bin/bash
# TraceBack — Clean Slate / Viva Reset Script
cd "$(dirname "$0")"

echo "=========================================="
echo " TraceBack // Resetting Database to Clean Slate"
echo "=========================================="

# 1. Backup existing data
BACKUP_DIR="data_backup_$(date +%Y%m%d_%H%M%S)"
cp -r data "$BACKUP_DIR"
echo "[✓] Backup created at: $BACKUP_DIR"

# 2. Reset counters to 0 (Next IDs will be L001, F001, N001, C001)
cat << 'CSV' > data/counters.csv
lostCounter,foundCounter,notifCounter,claimCounter
0,0,0,0
CSV
echo "[✓] Counters reset to 0 (L001, F001, C001)"

# 3. Clean items.csv (Keep header only)
cat << 'CSV' > data/items.csv
type,id,name,category,color,description,location,reportDate,status,extraField,reporterId,imagePath
CSV
echo "[✓] items.csv cleared"

# 4. Clean claims.csv (Keep header only)
cat << 'CSV' > data/claims.csv
id,itemId,claimantName,claimantContact,proofDescription,claimDate,status,claimantId,proofImagePath,handoverToken
CSV
echo "[✓] claims.csv cleared"

# 5. Clean notifications.csv (Keep header only)
cat << 'CSV' > data/notifications.csv
id,message,queryItemId,matchedItemId,score,isRead
CSV
echo "[✓] notifications.csv cleared"

# 6. Clean notified_pairs.csv (Keep header only)
cat << 'CSV' > data/notified_pairs.csv
pairKey
CSV
echo "[✓] notified_pairs.csv cleared"

# 7. Clean test uploads
mkdir -p uploads
rm -f uploads/*
echo "[✓] Test upload images cleared"

echo "=========================================="
echo " Done! All data reset. Refresh your browser (Cmd + Shift + R)."
echo "=========================================="
