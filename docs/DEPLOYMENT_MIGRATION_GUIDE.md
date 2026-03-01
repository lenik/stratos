# Stratos Deployment Migration Guide

## 1. Introduction

This guide provides comprehensive instructions for migrating Stratos deployments between environments, upgrading versions, and transitioning from manual setups to Stratos-managed infrastructure.

## 2. Migration Scenarios

### 2.1 Supported Migration Types

| Migration Type | Description | Complexity |
|---------------|-------------|------------|
| Version Upgrade | Upgrading Stratos to newer version | Low |
| Server Migration | Moving to new physical/virtual server | Medium |
| Cloud Migration | Moving between cloud providers | High |
| Module Migration | Migrating specific modules | Medium |
| Database Migration | Migrating Stratos database | Medium |
| Full Environment | Complete environment migration | High |

## 3. Pre-Migration Checklist

### 3.1 Assessment

```bash
#!/bin/bash
# pre-migration-assessment.sh

echo "=== Stratos Pre-Migration Assessment ==="

# Check current version
stratos-cli version

# List installed modules
stratos-cli module list

# List managed domains
stratos-cli domain list

# List VM instances
stratos-cli vm list

# List IP addresses
stratos-cli ip list

# Check disk usage
du -sh /opt/strato/var/*

# Backup current configuration
stratos-cli backup create --all --output /tmp/pre-migration-backup
```

### 3.2 Backup Verification

```bash
#!/bin/bash
# verify-backup.sh

BACKUP_FILE="$1"

echo "Verifying backup: $BACKUP_FILE"

# Extract and verify
tar -tzf "$BACKUP_FILE" > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo "✓ Backup archive is valid"
else
    echo "✗ Backup archive is corrupted"
    exit 1
fi

# List contents
echo ""
echo "Backup contents:"
tar -tzf "$BACKUP_FILE"

# Verify checksum
if [ -f "${BACKUP_FILE}.sha256" ]; then
    sha256sum -c "${BACKUP_FILE}.sha256"
    if [ $? -eq 0 ]; then
        echo "✓ Checksum verification passed"
    else
        echo "✗ Checksum verification failed"
        exit 1
    fi
fi
```

## 4. Version Upgrade Migration

### 4.1 Minor Version Upgrade (1.x → 1.y)

```bash
#!/bin/bash
# upgrade-minor.sh

set -e

NEW_VERSION="${1:-latest}"

echo "Upgrading Stratos to version $NEW_VERSION"

# 1. Create backup
echo "Creating backup..."
stratos-cli backup create --all --output /opt/strato/var/backup/pre-upgrade-$(date +%Y%m%d)

# 2. Stop Stratos
echo "Stopping Stratos..."
systemctl stop stratos

# 3. Backup current installation
echo "Backing up current installation..."
cp -r /opt/strato /opt/strato.backup.$(date +%Y%m%d)

# 4. Download new version
echo "Downloading Stratos $NEW_VERSION..."
cd /tmp
wget https://releases.stratos.io/stratos-${NEW_VERSION}.tar.gz
wget https://releases.stratos.io/stratos-${NEW_VERSION}.tar.gz.sha256

# 5. Verify download
echo "Verifying download..."
sha256sum -c stratos-${NEW_VERSION}.tar.gz.sha256

# 6. Extract
echo "Extracting..."
tar -xzf stratos-${NEW_VERSION}.tar.gz

# 7. Run upgrade script
echo "Running upgrade..."
cd stratos-${NEW_VERSION}
./upgrade.sh --preserve-config

# 8. Verify configuration
echo "Verifying configuration..."
stratos-cli config validate

# 9. Start Stratos
echo "Starting Stratos..."
systemctl start stratos

# 10. Verify upgrade
echo "Verifying upgrade..."
sleep 5
stratos-cli version

# 11. Run health checks
echo "Running health checks..."
stratos-cli health check --all

echo "Upgrade completed successfully!"
```

### 4.2 Major Version Upgrade (1.x → 2.x)

```bash
#!/bin/bash
# upgrade-major.sh

set -e

NEW_VERSION="${1:-2.0.0}"

echo "=== Major Version Upgrade to $NEW_VERSION ==="
echo "WARNING: This is a major version upgrade with breaking changes"

# 1. Review breaking changes
echo ""
echo "Please review breaking changes in:"
echo "https://docs.stratos.io/migration/v2-breaking-changes.md"
echo ""
read -p "Have you reviewed the breaking changes? (yes/no): " confirmed
if [ "$confirmed" != "yes" ]; then
    echo "Upgrade aborted"
    exit 1
fi

# 2. Create comprehensive backup
echo "Creating comprehensive backup..."
stratos-cli backup create --all --output /opt/strato/var/backup/pre-v2-upgrade
stratos-cli export all --output /opt/strato/var/backup/v1-export.json

# 3. Stop all managed services
echo "Stopping managed services..."
stratos-cli module stop --all

# 4. Stop Stratos
systemctl stop stratos

# 5. Export database schema
echo "Exporting database..."
sqlite3 /opt/strato/var/stratos.db ".dump" > /opt/strato/var/backup/database-v1.sql

# 6. Install new version
echo "Installing Stratos v2..."
cd /tmp
wget https://releases.stratos.io/stratos-${NEW_VERSION}.tar.gz
tar -xzf stratos-${NEW_VERSION}.tar.gz
cd stratos-${NEW_VERSION}

# 7. Run migration assistant
echo "Running migration assistant..."
./migrate-v2.sh \
    --config-dir /opt/strato/etc \
    --data-dir /opt/strato/var \
    --database /opt/strato/var/stratos.db

# 8. Migrate module configurations
echo "Migrating module configurations..."
for module_config in /opt/strato/etc/modules/*.conf; do
    module_name=$(basename "$module_config" .conf)
    echo "Migrating $module_name..."
    ./migrate-module-config.sh "$module_config" v1 v2
done

# 9. Update module binaries
echo "Updating modules..."
stratos-cli module update --all

# 10. Validate migration
echo "Validating migration..."
stratos-cli config validate
stratos-cli database check

# 11. Start Stratos
systemctl start stratos

# 12. Verify services
echo "Verifying services..."
stratos-cli health check --all

# 13. Start managed services
echo "Starting managed services..."
stratos-cli module start --all

echo ""
echo "=== Migration Complete ==="
echo "Please verify all services and review the migration log:"
echo "/opt/strato/var/log/migration-v2.log"
```

## 5. Server Migration

### 5.1 Same Architecture Migration

```bash
#!/bin/bash
# migrate-server.sh

set -e

SOURCE_SERVER="${1:-source.stratos.local}"
TARGET_SERVER="${2:-target.stratos.local}"
SSH_KEY="${3:-~/.ssh/id_rsa}"

echo "=== Server Migration ==="
echo "Source: $SOURCE_SERVER"
echo "Target: $TARGET_SERVER"

# PHASE 1: PREPARATION (Source Server)
echo ""
echo "=== Phase 1: Preparation ==="

# 1. Create full backup on source
echo "Creating full backup on source..."
ssh -i "$SSH_KEY" "$SOURCE_SERVER" "
    set -e
    stratos-cli backup create --all --output /tmp/stratos-full-backup
    stratos-cli export all --output /tmp/stratos-export.json
    tar -czf /tmp/stratos-etc-backup.tar.gz /opt/strato/etc
    tar -czf /tmp/stratos-var-backup.tar.gz /opt/strato/var/log /opt/strato/var/backup
"

# 2. Copy backups to target
echo "Copying backups to target..."
scp -i "$SSH_KEY" \
    "$SOURCE_SERVER:/tmp/stratos-full-backup"* \
    "$SOURCE_SERVER:/tmp/stratos-export.json" \
    "$SOURCE_SERVER:/tmp/stratos-etc-backup.tar.gz" \
    "$SOURCE_SERVER:/tmp/stratos-var-backup.tar.gz" \
    /tmp/

scp -i "$SSH_KEY" \
    /tmp/stratos-* \
    "$TARGET_SERVER:/tmp/"

# PHASE 2: TARGET PREPARATION
echo ""
echo "=== Phase 2: Target Preparation ==="

# 1. Install Stratos on target
echo "Installing Stratos on target..."
ssh -i "$SSH_KEY" "$TARGET_SERVER" "
    set -e
    # Install dependencies
    apt-get update
    apt-get install -y wget curl sqlite3
    
    # Download and install Stratos
    cd /tmp
    wget https://releases.stratos.io/stratos-latest.tar.gz
    tar -xzf stratos-latest.tar.gz
    cd stratos-*
    ./install.sh --prefix /opt/strato
"

# 2. Stop Stratos on target
ssh -i "$SSH_KEY" "$TARGET_SERVER" "systemctl stop stratos || true"

# PHASE 3: DATA MIGRATION
echo ""
echo "=== Phase 3: Data Migration ==="

# 1. Restore configuration
echo "Restoring configuration..."
ssh -i "$SSH_KEY" "$TARGET_SERVER" "
    set -e
    tar -xzf /tmp/stratos-etc-backup.tar.gz -C /
    chown -R strato:strato /opt/strato/etc
"

# 2. Restore database
echo "Restoring database..."
ssh -i "$SSH_KEY" "$TARGET_SERVER" "
    set -e
    stratos-cli backup restore /tmp/stratos-full-backup --force
"

# 3. Restore logs and data
echo "Restoring logs and data..."
ssh -i "$SSH_KEY" "$TARGET_SERVER" "
    set -e
    tar -xzf /tmp/stratos-var-backup.tar.gz -C /opt/strato/var/
    chown -R strato:strato /opt/strato/var
"

# PHASE 4: CONFIGURATION UPDATE
echo ""
echo "=== Phase 4: Configuration Update ==="

# Update server-specific settings
ssh -i "$SSH_KEY" "$TARGET_SERVER" "
    set -e
    # Update hostname in config
    sed -i 's/hostname = .*/hostname = $(hostname)/' /opt/strato/etc/stratos.conf
    
    # Update IP addresses if needed
    # Update external URLs
"

# PHASE 5: VERIFICATION
echo ""
echo "=== Phase 5: Verification ==="

# 1. Start Stratos on target
echo "Starting Stratos on target..."
ssh -i "$SSH_KEY" "$TARGET_SERVER" "systemctl start stratos"

# 2. Wait for startup
sleep 10

# 3. Verify services
echo "Verifying services..."
ssh -i "$SSH_KEY" "$TARGET_SERVER" "
    stratos-cli version
    stratos-cli health check --all
    stratos-cli module list
"

# PHASE 6: DNS MIGRATION (Optional)
echo ""
echo "=== Phase 6: DNS Migration ==="
echo "Update DNS records to point to new server:"
echo "  - Update A records for managed domains"
echo "  - Update nameserver records if applicable"
echo ""
read -p "Press enter when DNS migration is complete"

# PHASE 7: FINALIZATION
echo ""
echo "=== Phase 7: Finalization ==="

# 1. Verify all modules
echo "Verifying modules..."
ssh -i "$SSH_KEY" "$TARGET_SERVER" "
    stratos-cli module health --all
"

# 2. Test web access
echo "Testing web access..."
curl -k https://"$TARGET_SERVER":8443/api/v1/health

echo ""
echo "=== Migration Complete ==="
echo ""
echo "Next steps:"
echo "1. Verify all managed services are running"
echo "2. Update DNS records"
echo "3. Monitor logs for errors"
echo "4. Decommission old server after verification period"
```

### 5.2 Cross-Platform Migration (Linux → Different Linux Distro)

```bash
#!/bin/bash
# migrate-cross-platform.sh

set -e

SOURCE_PLATFORM="${1:-debian}"
TARGET_PLATFORM="${2:-ubuntu}"

echo "=== Cross-Platform Migration ==="
echo "From: $SOURCE_PLATFORM"
echo "To: $TARGET_PLATFORM"

# Platform-specific adjustments
case "$TARGET_PLATFORM" in
    ubuntu)
        PACKAGE_MANAGER="apt-get"
        SERVICE_MANAGER="systemctl"
        ;;
    centos|rhel)
        PACKAGE_MANAGER="yum"
        SERVICE_MANAGER="systemctl"
        ;;
    alpine)
        PACKAGE_MANAGER="apk"
        SERVICE_MANAGER="rc-service"
        ;;
    *)
        echo "Unsupported target platform: $TARGET_PLATFORM"
        exit 1
        ;;
esac

# Migration steps with platform adaptation
echo "Migrating with platform adjustments for $TARGET_PLATFORM..."

# 1. Export configuration in platform-neutral format
stratos-cli export config --format json --output /tmp/config-export.json

# 2. Convert paths if necessary
# Debian/Ubuntu: /opt/strato
# RHEL/CentOS: /usr/local/strato
# Alpine: /usr/share/strato

case "$TARGET_PLATFORM" in
    centos|rhel)
        TARGET_PREFIX="/usr/local/strato"
        ;;
    alpine)
        TARGET_PREFIX="/usr/share/strato"
        ;;
    *)
        TARGET_PREFIX="/opt/strato"
        ;;
esac

# 3. Install on target with platform-specific commands
ssh "$TARGET_SERVER" "
    # Install dependencies
    $PACKAGE_MANAGER install -y wget curl sqlite3 openssl
    
    # Create user
    useradd -r -s /bin/false strato || true
    
    # Extract with platform-specific prefix
    tar -xzf /tmp/stratos-latest.tar.gz -C $TARGET_PREFIX
"

# 4. Adjust service configuration
case "$SERVICE_MANAGER" in
    systemctl)
        scp stratos.service "$TARGET_SERVER:/etc/systemd/system/"
        ssh "$TARGET_SERVER" "systemctl daemon-reload"
        ;;
    rc-service)
        scp stratos-openrc "$TARGET_SERVER:/etc/init.d/stratos"
        ssh "$TARGET_SERVER" "rc-update add stratos default"
        ;;
esac

# Continue with standard migration...
```

## 6. Cloud Provider Migration

### 6.1 AWS to GCP Migration

```bash
#!/bin/bash
# migrate-aws-to-gcp.sh

set -e

AWS_REGION="${1:-us-east-1}"
GCP_PROJECT="${2:-my-project}"
GCP_REGION="${3:-us-central1}"

echo "=== AWS to GCP Migration ==="

# 1. Export AWS resources
echo "Exporting AWS resources..."

# Export EC2 instances
aws ec2 describe-instances \
    --region "$AWS_REGION" \
    --query 'Reservations[].Instances[]' \
    > /tmp/aws-instances.json

# Export EBS volumes
aws ec2 describe-volumes \
    --region "$AWS_REGION" \
    > /tmp/aws-volumes.json

# Export Elastic IPs
aws ec2 describe-addresses \
    --region "$AWS_REGION" \
    > /tmp/aws-eips.json

# Export Route53 records
aws route53 list-resource-record-sets \
    --hosted-zone-id YOUR_ZONE_ID \
    > /tmp/aws-dns-records.json

# 2. Create GCP equivalents
echo "Creating GCP resources..."

# Create VM instances
jq -r '.[] | @base64' /tmp/aws-instances.json | while read -r instance; do
    _jq() {
        echo ${instance} | base64 --decode | jq -r ${1}
    }
    
    instance_type=$(_jq '.InstanceType')
    # Map AWS instance type to GCP machine type
    gcp_machine_type=$(map-instance-type "$instance_type")
    
    gcloud compute instances create \
        "stratos-vm-$(uuidgen | cut -d'-' -f1)" \
        --project "$GCP_PROJECT" \
        --zone "$GCP_REGION-a" \
        --machine-type "$gcp_machine_type" \
        --image-family debian-11 \
        --image-project debian-cloud
done

# Create external IP addresses
gcloud compute addresses create stratos-ip-pool \
    --project "$GCP_PROJECT" \
    --region "$GCP_REGION" \
    --addresses $(jq -r '.[].PublicIp' /tmp/aws-eips.json | tr '\n' ',')

# 3. Migrate data
echo "Migrating data..."

# Create snapshot from AWS EBS
aws ec2 create-snapshot \
    --volume-id vol-xxxxx \
    --description "Migration snapshot"

# Export snapshot to S3
aws ec2 export-snapshot \
    --snapshot-id snap-xxxxx \
    --export-to-s3-task \
        "DiskContainerFormat=vmdk,S3Bucket=export-bucket"

# Import to GCP
gsutil cp gs://export-bucket/snapshot.vmdk gs://$GCP_PROJECT-images/

gcloud compute images import stratos-migrated \
    --source-uri=gs://$GCP_PROJECT-images/snapshot.vmdk \
    --project "$GCP_PROJECT"

# 4. Update Stratos configuration
echo "Updating Stratos configuration..."

stratos-cli config set vm.provider gcp
stratos-cli config set gcp.project "$GCP_PROJECT"
stratos-cli config set gcp.region "$GCP_REGION"

# 5. Re-register VM instances in Stratos
jq -r '.[].InstanceId' /tmp/aws-instances.json | while read -r aws_id; do
    # Find corresponding GCP instance
    gcp_instance=$(gcloud compute instances list \
        --filter="name~'$aws_id'" \
        --format="value(name)")
    
    stratos-cli vm register \
        --provider gcp \
        --instance-id "$gcp_instance" \
        --region "$GCP_REGION"
done

# 6. Migrate DNS
echo "Migrating DNS..."

# Export DNS from Route53
# Import to Cloud DNS
gcloud dns record-sets import zone-file \
    --zone-file /tmp/route53-zone-file.txt \
    --zone my-zone \
    --project "$GCP_PROJECT"
```

### 6.2 Multi-Cloud Synchronization

```bash
#!/bin/bash
# sync-multi-cloud.sh

set -e

PRIMARY_CLOUD="${1:-aws}"
SECONDARY_CLOUD="${2:-gcp}"

echo "=== Multi-Cloud Synchronization ==="

# 1. Export from primary
echo "Exporting from primary cloud ($PRIMARY_CLOUD)..."
stratos-cli export vm --provider "$PRIMARY_CLOUD" --output /tmp/primary-vms.json
stratos-cli export config --output /tmp/primary-config.json

# 2. Import to secondary
echo "Importing to secondary cloud ($SECONDARY_CLOUD)..."
stratos-cli import vm --provider "$SECONDARY_CLOUD" --input /tmp/primary-vms.json
stratos-cli import config --input /tmp/primary-config.json --merge

# 3. Synchronize configurations
echo "Synchronizing configurations..."
stratos-cli sync config \
    --from "$PRIMARY_CLOUD" \
    --to "$SECONDARY_CLOUD" \
    --conflict-resolution keep-newest

# 4. Verify synchronization
echo "Verifying synchronization..."
stratos-cli compare \
    --source "$PRIMARY_CLOUD" \
    --target "$SECONDARY_CLOUD" \
    --output /tmp/sync-report.json

# 5. Set up continuous sync (optional)
echo "Setting up continuous synchronization..."
crontab -l | {
    cat
    echo "0 */6 * * * /opt/strato/bin/sync-multi-cloud.sh $PRIMARY_CLOUD $SECONDARY_CLOUD"
} | crontab -
```

## 7. Module Migration

### 7.1 Module Backup and Restore

```bash
#!/bin/bash
# migrate-module.sh

set -e

MODULE_NAME="${1:-nginx}"
TARGET_SERVER="${2:-localhost}"

echo "=== Migrating Module: $MODULE_NAME ==="

# 1. Backup module
echo "Creating module backup..."
stratos-cli module backup "$MODULE_NAME" \
    --output /tmp/${MODULE_NAME}-backup.tar.gz \
    --include-data \
    --include-config \
    --include-logs

# 2. Export module configuration
echo "Exporting configuration..."
stratos-cli module config export "$MODULE_NAME" \
    --format json \
    --output /tmp/${MODULE_NAME}-config.json

# 3. Copy to target
if [ "$TARGET_SERVER" != "localhost" ]; then
    echo "Copying to target server..."
    scp /tmp/${MODULE_NAME}-backup.tar.gz "$TARGET_SERVER:/tmp/"
    scp /tmp/${MODULE_NAME}-config.json "$TARGET_SERVER:/tmp/"
fi

# 4. Install module on target (if not installed)
echo "Ensuring module is installed on target..."
ssh "$TARGET_SERVER" "
    stratos-cli module install $MODULE_NAME || true
"

# 5. Stop module on target
ssh "$TARGET_SERVER" "
    stratos-cli module stop $MODULE_NAME || true
"

# 6. Restore on target
echo "Restoring module on target..."
ssh "$TARGET_SERVER" "
    stratos-cli module restore $MODULE_NAME \
        --input /tmp/${MODULE_NAME}-backup.tar.gz \
        --force
"

# 7. Import configuration
echo "Importing configuration..."
ssh "$TARGET_SERVER" "
    stratos-cli module config import $MODULE_NAME \
        --input /tmp/${MODULE_NAME}-config.json \
        --merge
"

# 8. Start module
echo "Starting module..."
ssh "$TARGET_SERVER" "
    stratos-cli module start $MODULE_NAME
"

# 9. Verify
echo "Verifying module..."
ssh "$TARGET_SERVER" "
    stratos-cli module health $MODULE_NAME
"

echo "Module migration complete!"
```

### 7.2 Module Version Migration

```bash
#!/bin/bash
# migrate-module-version.sh

set -e

MODULE_NAME="${1:-nginx}"
FROM_VERSION="${2:-1.24.0}"
TO_VERSION="${3:-1.25.3}"

echo "=== Migrating $MODULE_NAME from $FROM_VERSION to $TO_VERSION ==="

# 1. Check compatibility
echo "Checking compatibility..."
stratos-cli module check-compatibility "$MODULE_NAME" "$TO_VERSION"

# 2. Backup current version
echo "Creating backup..."
stratos-cli module backup "$MODULE_NAME" \
    --output /tmp/${MODULE_NAME}-${FROM_VERSION}-backup.tar.gz

# 3. Export data
echo "Exporting data..."
stratos-cli module export-data "$MODULE_NAME" \
    --output /tmp/${MODULE_NAME}-data-export.tar.gz

# 4. Upgrade module
echo "Upgrading module..."
stratos-cli module upgrade "$MODULE_NAME" "$TO_VERSION"

# 5. Migrate configuration
echo "Migrating configuration..."
stratos-cli module migrate-config "$MODULE_NAME" \
    --from "$FROM_VERSION" \
    --to "$TO_VERSION"

# 6. Import data
echo "Importing data..."
stratos-cli module import-data "$MODULE_NAME" \
    --input /tmp/${MODULE_NAME}-data-export.tar.gz

# 7. Validate
echo "Validating upgrade..."
stratos-cli module validate "$MODULE_NAME"

# 8. Test
echo "Running tests..."
stratos-cli module test "$MODULE_NAME"

# 9. Rollback plan (if needed)
echo ""
echo "Rollback command (if needed):"
echo "stratos-cli module restore $MODULE_NAME --input /tmp/${MODULE_NAME}-${FROM_VERSION}-backup.tar.gz"
```

## 8. Database Migration

### 8.1 SQLite to PostgreSQL Migration

```bash
#!/bin/bash
# migrate-db-sqlite-to-postgres.sh

set -e

PG_HOST="${1:-localhost}"
PG_PORT="${2:-5432}"
PG_DB="${3:-stratos}"
PG_USER="${4:-stratos}"

echo "=== Database Migration: SQLite to PostgreSQL ==="

# 1. Backup SQLite database
echo "Backing up SQLite database..."
sqlite3 /opt/strato/var/stratos.db ".backup '/tmp/stratos-backup.db'"

# 2. Export SQLite to SQL
echo "Exporting SQLite to SQL..."
sqlite3 /opt/strato/var/stratos.db ".dump" > /tmp/sqlite-export.sql

# 3. Convert SQLite SQL to PostgreSQL
echo "Converting to PostgreSQL format..."
python3 /opt/strato/tools/convert-sqlite-to-pg.py \
    --input /tmp/sqlite-export.sql \
    --output /tmp/postgres-import.sql

# 4. Create PostgreSQL database
echo "Creating PostgreSQL database..."
psql -h "$PG_HOST" -p "$PG_PORT" -U "$PG_USER" -d postgres <<EOF
CREATE DATABASE $PG_DB;
CREATE USER $PG_USER WITH PASSWORD 'secure_password';
GRANT ALL PRIVILEGES ON DATABASE $PG_DB TO $PG_USER;
EOF

# 5. Import to PostgreSQL
echo "Importing to PostgreSQL..."
psql -h "$PG_HOST" -p "$PG_PORT" -U "$PG_USER" -d "$PG_DB" \
    -f /tmp/postgres-import.sql

# 6. Update Stratos configuration
echo "Updating Stratos configuration..."
stratos-cli config set database.type postgresql
stratos-cli config set database.host "$PG_HOST"
stratos-cli config set database.port "$PG_PORT"
stratos-cli config set database.name "$PG_DB"
stratos-cli config set database.user "$PG_USER"
stratos-cli config set database.password "secure_password"

# 7. Test connection
echo "Testing database connection..."
stratos-cli database test-connection

# 8. Migrate
echo "Running database migration..."
stratos-cli database migrate

# 9. Verify
echo "Verifying migration..."
stratos-cli database check

echo "Database migration complete!"
```

## 9. Rollback Procedures

### 9.1 Emergency Rollback

```bash
#!/bin/bash
# emergency-rollback.sh

set -e

BACKUP_FILE="${1:-/opt/strato/var/backup/latest}"

echo "=== EMERGENCY ROLLBACK ==="
echo "WARNING: This will rollback Stratos to a previous state"
echo "Backup file: $BACKUP_FILE"
echo ""

read -p "Are you sure you want to proceed? (yes/no): " confirm
if [ "$confirm" != "yes" ]; then
    echo "Rollback aborted"
    exit 1
fi

# 1. Stop Stratos
echo "Stopping Stratos..."
systemctl stop stratos

# 2. Stop all managed services
echo "Stopping managed services..."
stratos-cli module stop --all || true

# 3. Backup current state
echo "Creating backup of current state..."
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
stratos-cli backup create --all --output "/opt/strato/var/backup/pre-rollback-$TIMESTAMP"

# 4. Restore from backup
echo "Restoring from backup..."
stratos-cli backup restore "$BACKUP_FILE" --force

# 5. Restore configuration
echo "Restoring configuration..."
cp -r /opt/strato.backup/* /opt/strato/ 2>/dev/null || true

# 6. Start Stratos
echo "Starting Stratos..."
systemctl start stratos

# 7. Verify
echo "Verifying rollback..."
sleep 5
stratos-cli version
stratos-cli health check --all

echo ""
echo "=== Rollback Complete ==="
echo "Please verify all services and data"
echo "If issues persist, check logs: /opt/strato/var/log/"
```

## 10. Post-Migration Verification

### 10.1 Verification Checklist

```bash
#!/bin/bash
# post-migration-verification.sh

echo "=== Post-Migration Verification ==="

ERRORS=0

# 1. Version check
echo -n "Checking version... "
if stratos-cli version > /dev/null 2>&1; then
    echo "✓"
else
    echo "✗"
    ((ERRORS++))
fi

# 2. Configuration validation
echo -n "Validating configuration... "
if stratos-cli config validate > /dev/null 2>&1; then
    echo "✓"
else
    echo "✗"
    ((ERRORS++))
fi

# 3. Database check
echo -n "Checking database... "
if stratos-cli database check > /dev/null 2>&1; then
    echo "✓"
else
    echo "✗"
    ((ERRORS++))
fi

# 4. Module health
echo "Checking modules..."
stratos-cli module list --format json | jq -r '.[].name' | while read -r module; do
    echo -n "  - $module: "
    if stratos-cli module health "$module" > /dev/null 2>&1; then
        echo "✓"
    else
        echo "✗"
        ((ERRORS++))
    fi
done

# 5. Domain verification
echo "Checking domains..."
stratos-cli domain list --format json | jq -r '.[].name' | while read -r domain; do
    echo -n "  - $domain: "
    if dig +short "$domain" > /dev/null; then
        echo "✓"
    else
        echo "✗"
        ((ERRORS++))
    fi
done

# 6. Certificate check
echo "Checking certificates..."
stratos-cli certificate list --expiring 30 --format json | jq -r '.[].domain' | while read -r domain; do
    echo -n "  - $domain: "
    if openssl s_client -connect "$domain:443" > /dev/null 2>&1; then
        echo "✓"
    else
        echo "✗"
        ((ERRORS++))
    fi
done

# 7. Web access test
echo -n "Testing web access... "
if curl -k https://localhost:8443/api/v1/health > /dev/null 2>&1; then
    echo "✓"
else
    echo "✗"
    ((ERRORS++))
fi

# 8. API test
echo -n "Testing API... "
if curl -k https://localhost:8443/api/v1/status > /dev/null 2>&1; then
    echo "✓"
else
    echo "✗"
    ((ERRORS++))
fi

echo ""
if [ $ERRORS -eq 0 ]; then
    echo "✓ All verification checks passed!"
else
    echo "✗ $ERRORS verification checks failed"
    echo "Please review the failures and address them"
    exit 1
fi
```

## 11. Migration Troubleshooting

### 11.1 Common Issues

| Issue | Symptom | Solution |
|-------|---------|----------|
| Permission errors | "Permission denied" | Run `chown -R strato:strato /opt/strato` |
| Database lock | "Database is locked" | Stop Stratos, remove `/opt/strato/var/stratos.db-shm` and `*.db-wal` |
| Module fails to start | Service won't start | Check logs: `journalctl -u stratos -f` |
| Port conflicts | "Address already in use" | Update port in config or stop conflicting service |
| SSL certificate errors | Certificate validation fails | Reinstall certificates: `stratos-cli cert reinstall` |
| DNS not resolving | Domains not resolving | Check DNS configuration and propagation |
| API timeout | Request timeout | Increase timeout in config, check network |

### 11.2 Log Analysis

```bash
#!/bin/bash
# analyze-logs.sh

echo "=== Stratos Log Analysis ==="

LOG_DIR="/opt/strato/var/log"

# Recent errors
echo "Recent errors:"
grep -i error "$LOG_DIR"/*.log | tail -20

# Migration-specific logs
echo ""
echo "Migration logs:"
grep -i migrate "$LOG_DIR"/*.log | tail -20

# Module errors
echo ""
echo "Module errors:"
grep -i "module.*error" "$LOG_DIR"/*.log | tail -20

# Database errors
echo ""
echo "Database errors:"
grep -i "database.*error" "$LOG_DIR"/*.log | tail -20

# Permission issues
echo ""
echo "Permission issues:"
grep -i "permission\|denied" "$LOG_DIR"/*.log | tail -20
```

## 12. Migration Best Practices

1. **Always backup first** - Create comprehensive backups before any migration
2. **Test in staging** - Always test migration in a staging environment
3. **Document everything** - Keep detailed logs of all migration steps
4. **Have rollback plan** - Always have a tested rollback procedure
5. **Schedule maintenance window** - Plan for downtime if needed
6. **Notify stakeholders** - Inform users of planned maintenance
7. **Monitor closely** - Watch logs and metrics during and after migration
8. **Verify thoroughly** - Use automated verification scripts
9. **Keep old system** - Don't decommission old system immediately
10. **Update documentation** - Keep runbooks and docs current
