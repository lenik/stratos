# Stratos Project TODO

## Project Overview
Build a comprehensive server management platform with domain management, VM orchestration, IP management, and pluggable module system.

**Target Version**: 1.0.0  
**Language**: C++17, Python 3.9+  
**Platform**: Linux (Debian 11+, Ubuntu 20.04+)

---

## Phase 1: Project Foundation ✅

### 1.1 Directory Structure
- [x] t1. Create main project directories
- [x] t2. Set up build system (meson)
- [x] t3. Configure dependency management
- [x] t4. Create documentation structure

### 1.2 Build System
- [ ] t5. Create meson build files for core
- [ ] t6. Create meson build files for modules
- [ ] t7. Set up dependency installation script
- [ ] t8. Create build scripts (debug, release)

### 1.3 Development Environment
- [ ] t9. Create Docker development environment
- [ ] t10. Set up coding standards (.clang-format, .clang-tidy)
- [ ] t11. Create git hooks (pre-commit, pre-push)
- [ ] t12. Set up CI/CD configuration

---

## Phase 2: Core Engine

### 2.1 Core Infrastructure
- [ ] t13. Implement Configuration Manager
  - [ ] t14. INI file parser
  - [ ] t15. JSON configuration support
  - [ ] t16. Environment variable overrides
  - [ ] t17. Configuration validation
- [ ] t18. Implement Logger
  - [ ] t19. Multi-level logging (DEBUG, INFO, WARNING, ERROR, CRITICAL)
  - [ ] t20. File rotation
  - [ ] t21. Async logging
  - [ ] t22. Log formatting
- [ ] t23. Implement Database Manager
  - [ ] t24. SQLite wrapper
  - [ ] t25. Connection pooling
  - [ ] t26. Migration system
  - [ ] t27. Backup/restore
- [ ] t28. Implement Event System
  - [ ] t29. Event dispatcher
  - [ ] t30. Event handlers
  - [ ] t31. Async event processing

### 2.2 System Services
- [ ] t32. Implement Service Manager
  - [ ] t33. Systemd integration
  - [ ] t34. Service lifecycle management
  - [ ] t35. Health monitoring
- [ ] t36. Implement Process Manager
  - [ ] t37. Process spawning
  - [ ] t38. Process monitoring
  - [ ] t39. Signal handling
  - [ ] t40. Graceful shutdown

### 2.3 Security
- [ ] t41. Implement Authentication Manager
  - [ ] t42. JWT token generation/validation
  - [ ] t43. Password hashing (bcrypt)
  - [ ] t44. Session management
  - [ ] t45. API key management
- [ ] t46. Implement Authorization System
  - [ ] t47. Role-based access control (RBAC)
  - [ ] t48. Permission checking
  - [ ] t49. Resource-level permissions
- [ ] t50. Implement Certificate Manager
  - [ ] t51. Certificate storage
  - [ ] t52. Certificate validation
  - [ ] t53. Auto-renewal scheduling

---

## Phase 3: Web Interface (CivetWeb)

### 3.1 Embedded Web Server
- [ ] t54. Integrate CivetWeb
  - [ ] t55. HTTP/HTTPS configuration
  - [ ] t56. SSL/TLS setup
  - [ ] t57. Request routing
  - [ ] t58. Static file serving
- [ ] t59. Implement Request Handler
  - [ ] t60. REST API framework
  - [ ] t61. JSON request/response
  - [ ] t62. Error handling
  - [ ] t63. Request validation

### 3.2 REST API
- [ ] t64. Authentication endpoints
  - [ ] t65. POST /api/v1/auth/login
  - [ ] t66. POST /api/v1/auth/logout
  - [ ] t67. POST /api/v1/auth/refresh
- [ ] t68. Domain endpoints
  - [ ] t69. GET /api/v1/domains
  - [ ] t70. POST /api/v1/domains
  - [ ] t71. GET /api/v1/domains/:id
  - [ ] t72. PUT /api/v1/domains/:id
  - [ ] t73. DELETE /api/v1/domains/:id
  - [ ] t74. GET /api/v1/domains/:id/dns
  - [ ] t75. PUT /api/v1/domains/:id/dns
- [ ] t76. Certificate endpoints
  - [ ] t77. GET /api/v1/certificates
  - [ ] t78. POST /api/v1/certificates
  - [ ] t79. POST /api/v1/certificates/:id/renew
  - [ ] t80. DELETE /api/v1/certificates/:id
- [ ] t81. VM endpoints
  - [ ] t82. GET /api/v1/vms
  - [ ] t83. POST /api/v1/vms
  - [ ] t84. POST /api/v1/vms/:id/start
  - [ ] t85. POST /api/v1/vms/:id/stop
  - [ ] t86. POST /api/v1/vms/:id/restart
  - [ ] t87. GET /api/v1/vms/:id/console
- [ ] t88. IP endpoints
  - [ ] t89. GET /api/v1/ips
  - [ ] t90. POST /api/v1/ips
  - [ ] t91. POST /api/v1/ips/:id/associate
  - [ ] t92. POST /api/v1/ips/:id/release
- [ ] t93. Module endpoints
  - [ ] t94. GET /api/v1/modules
  - [ ] t95. GET /api/v1/modules/:name
  - [ ] t96. POST /api/v1/modules/:name/install
  - [ ] t97. POST /api/v1/modules/:name/uninstall
  - [ ] t98. POST /api/v1/modules/:name/configure
  - [ ] t99. POST /api/v1/modules/:name/start
  - [ ] t100. POST /api/v1/modules/:name/stop
  - [ ] t101. POST /api/v1/modules/:name/reload
  - [ ] t102. GET /api/v1/modules/:name/health
  - [ ] t103. GET /api/v1/modules/:name/metrics

### 3.3 Web UI
- [ ] t104. Create HTML/CSS/JS frontend
  - [ ] t105. Dashboard
  - [ ] t106. Domain management page
  - [ ] t107. VM management page
  - [ ] t108. Module management page
  - [ ] t109. Settings page
- [ ] t110. Implement JavaScript API client
- [ ] t111. Create real-time charts (Chart.js)
- [ ] t112. Implement WebSocket for live updates

---

## Phase 4: Domain Management

### 4.1 Registrar Integration
- [ ] t113. Create DomainRegistrar base class
- [ ] t114. Implement NamecheapAdapter
  - [ ] t115. API authentication
  - [ ] t116. Domain listing
  - [ ] t117. Domain registration
  - [ ] t118. Domain renewal
  - [ ] t119. DNS management
  - [ ] t120. Nameserver updates
- [ ] t121. Implement GoDaddyAdapter
  - [ ] t122. API authentication
  - [ ] t123. Domain listing
  - [ ] t124. Domain management
  - [ ] t125. DNS management
- [ ] t126. Implement CloudflareAdapter (optional)
- [ ] t127. Create RegistrarFactory

### 4.2 DNS Management
- [ ] t128. Implement DNS Manager
  - [ ] t129. Record types (A, AAAA, CNAME, MX, TXT, NS, SOA)
  - [ ] t130. DNS propagation checking
  - [ ] t131. DNS validation
- [ ] t132. Implement Local DNS Server (optional)
  - [ ] t133. BIND integration
  - [ ] t134. PowerDNS integration

### 4.3 Certificate Management
- [ ] t135. Integrate ACME library (libacme++ or UACME)
- [ ] t136. Implement CertificateManager
  - [ ] t137. Certificate request (DV, OV, EV)
  - [ ] t138. Certificate renewal
  - [ ] t139. Certificate revocation
  - [ ] t140. Auto-renewal scheduler
- [ ] t141. Implement Challenge Handlers
  - [ ] t142. HTTP-01 challenge
  - [ ] t143. DNS-01 challenge
  - [ ] t144. TLS-ALPN-01 challenge
- [ ] t145. Certificate deployment
  - [ ] t146. Deploy to modules
  - [ ] t147. Backup certificates
  - [ ] t148. Certificate chain management

### 4.4 Expiration Monitoring
- [ ] t149. Implement ExpirationMonitor
  - [ ] t150. Domain expiration tracking
  - [ ] t151. Certificate expiration tracking
  - [ ] t152. Alert system (email, webhook)
  - [ ] t153. Auto-renewal triggers

---

## Phase 5: VM Management

### 5.1 Cloud Provider Abstraction
- [x] t154. Create CloudProvider interface
  - [x] t155. VM lifecycle methods
  - [x] t156. Instance types
  - [x] t157. Image management
  - [x] t158. Region/zone management
- [x] t159. Implement AWSProvider
  - [x] t160. EC2 integration
  - [x] t161. Instance operations (start, stop, terminate, reboot)
  - [x] t162. Instance monitoring
  - [x] t163. Tag management
- [x] t164. Implement GCPProvider
  - [x] t165. Compute Engine integration
  - [x] t166. Instance operations
  - [x] t167. Instance monitoring
- [x] t168. Implement AliyunProvider
  - [x] t169. ECS integration
  - [x] t170. Instance operations
- [x] t171. Create CloudProviderFactory

### 5.2 VM Orchestration
- [x] t172. Implement VMManager
  - [x] t173. VM creation wizard
  - [x] t174. VM configuration
  - [x] t175. VM scheduling
  - [x] t176. Resource allocation
- [x] t177. Implement VM State Machine
  - [x] t178. State transitions
  - [x] t179. State persistence
  - [x] t180. State synchronization
- [x] t181. Implement VM Monitoring
  - [x] t182. Health checks
  - [x] t183. Metrics collection
  - [x] t184. Alert triggers

### 5.3 VM Operations
- [x] t185. Implement VM Snapshots
  - [x] t186. Create snapshot
  - [x] t187. Restore snapshot
  - [x] t188. List snapshots
  - [x] t189. Delete snapshot
- [x] t190. Implement VM Backup
  - [x] t191. Automated backups
  - [x] t192. Backup scheduling
  - [x] t193. Backup retention
- [x] t194. Implement VM Migration
  - [x] t195. Live migration
  - [x] t196. Cold migration
  - [x] t197. Cross-cloud migration

---

## Phase 6: IP Address Management

### 6.1 IP Pool Management
- [x] t198. Implement IPManager
  - [x] t199. IP allocation
  - [x] t200. IP release
  - [x] t201. IP association
  - [x] t202. IP disassociation
- [x] t203. Implement IP Pools
  - [x] t204. IPv4 pools
  - [x] t205. IPv6 pools
  - [x] t206. Pool management
- [x] t207. Implement IP Tracking
  - [x] t208. Usage tracking
  - [x] t209. Cost tracking
  - [x] t210. Utilization reports

### 6.2 Cloud IP Integration
- [x] t211. AWS Elastic IP integration
- [x] t212. GCP Static IP integration
- [x] t213. Aliyun EIP integration
- [x] t214. IP synchronization

---

## Phase 7: Module System

### 7.1 Module Infrastructure
- [ ] t215. Implement ModuleManager
  - [ ] t216. Module discovery
  - [ ] t217. Module loading (dynamic libraries)
  - [ ] t218. Module unloading
  - [ ] t219. Module lifecycle management
- [ ] t220. Implement Module Interface (IStratosModule)
  - [ ] t221. Lifecycle methods
  - [ ] t222. Configuration methods
  - [ ] t223. Health check methods
  - [ ] t224. Metrics methods
- [ ] t225. Implement Module Registry
  - [ ] t226. Module metadata
  - [ ] t227. Module dependencies
  - [ ] t228. Module compatibility

### 7.2 Module Scripts
- [ ] t229. Create script runner
  - [ ] t230. Script execution
  - [ ] t231. Output capture
  - [ ] t232. Error handling
  - [ ] t233. Timeout handling
- [ ] t234. Implement script templates
  - [ ] t235. install.sh template
  - [ ] t236. uninstall.sh template
  - [ ] t237. deploy.sh template
  - [ ] t238. health-check.sh template
  - [ ] t239. backup.sh template
  - [ ] t240. restore.sh template

### 7.3 Module UI
- [ ] t241. Implement UI loader
  - [ ] t242. Setup UI rendering
  - [ ] t243. Dashboard rendering
  - [ ] t244. Chart integration
- [ ] t245. Create module configuration UI
  - [ ] t246. Form generation from schema
  - [ ] t247. Validation
  - [ ] t248. Save/load configuration

### 7.4 Built-in Modules

#### 7.4.1 Nginx Module
- [ ] t249. Create nginx module structure
- [ ] t250. Write manifest.json
- [ ] t251. Create installation script
- [ ] t252. Create configuration script
- [ ] t253. Create deployment script
- [ ] t254. Create health check script
- [ ] t255. Create backup/restore scripts
- [ ] t256. Create web access script
- [ ] t257. Create firewall script
- [ ] t258. Create metrics collection script
- [ ] t259. Create setup UI
- [ ] t260. Create dashboard UI
- [ ] t261. Write unit tests
- [ ] t262. Write integration tests
- [ ] t263. Write E2E tests

#### 7.4.2 Apache Module
- [ ] t264. Create apache module structure
- [ ] t265. Write manifest.json
- [ ] t266. Create lifecycle scripts
- [ ] t267. Create configuration templates
- [ ] t268. Write tests

#### 7.4.3 BIND Module
- [ ] t269. Create bind module structure
- [ ] t270. Write manifest.json
- [ ] t271. Create lifecycle scripts
- [ ] t272. Create zone management
- [ ] t273. Write tests

#### 7.4.4 PowerDNS Module
- [ ] t274. Create powerdns module structure
- [ ] t275. Write manifest.json
- [ ] t276. Create lifecycle scripts
- [ ] t277. Create database integration
- [ ] t278. Create API integration
- [ ] t279. Write tests

#### 7.4.5 PostgreSQL Module
- [ ] t280. Create postgresql module structure
- [ ] t281. Write manifest.json
- [ ] t282. Create lifecycle scripts
- [ ] t283. Create database initialization
- [ ] t284. Create backup/restore
- [ ] t285. Create replication setup
- [ ] t286. Write tests

#### 7.4.6 MySQL Module
- [ ] t287. Create mysql module structure
- [ ] t288. Write manifest.json
- [ ] t289. Create lifecycle scripts
- [ ] t290. Create database initialization
- [ ] t291. Create backup/restore
- [ ] t292. Write tests

---

## Phase 8: Module Testing Infrastructure ✅

### 8.1 Docker Sandbox
- [x] t293. Create strato-sandbox:bullseye Dockerfile
  - [x] t294. Base dependencies
  - [x] t295. Testing tools
  - [x] t296. Mock services
- [x] t297. Build and publish sandbox image
- [x] t298. Create sandbox orchestration scripts

### 8.2 Test Framework
- [x] t299. Create Python test base classes
- [x] t300. Create test utilities
- [x] t301. Create mock services
  - [x] t302. Mock DNS server
  - [x] t303. Mock CA server
  - [x] t304. Mock backend services
- [x] t305. Create test fixtures
  - [x] t306. Configuration fixtures
  - [x] t307. Certificate fixtures
  - [x] t308. Data fixtures

### 8.3 Test Execution
- [x] t309. Create test runner scripts
- [x] t310. Create docker-compose for tests
- [x] t311. Integrate with CI/CD
- [x] t312. Set up test reporting
- [x] t313. Configure coverage reporting

---

## Phase 9: CLI Tool

### 9.1 CLI Infrastructure
- [ ] t314. Create CLI framework
- [ ] t315. Implement command parser
- [ ] t316. Implement output formatters (table, JSON, YAML)
- [ ] t317. Implement color output
- [ ] t318. Implement progress indicators

### 9.2 CLI Commands
- [ ] t319. stratos-cli version
- [ ] t320. stratos-cli status
- [ ] t321. stratos-cli config
  - [ ] t322. config get
  - [ ] t323. config set
  - [ ] t324. config validate
- [ ] t325. stratos-cli backup
  - [ ] t326. backup create
  - [ ] t327. backup restore
  - [ ] t328. backup list
  - [ ] t329. backup delete
- [ ] t330. stratos-cli domain
  - [ ] t331. domain list
  - [ ] t332. domain register
  - [ ] t333. domain renew
  - [ ] t334. domain delete
  - [ ] t335. domain dns
- [ ] t336. stratos-cli certificate
  - [ ] t337. certificate list
  - [ ] t338. certificate request
  - [ ] t339. certificate renew
  - [ ] t340. certificate revoke
- [ ] t341. stratos-cli vm
  - [ ] t342. vm list
  - [ ] t343. vm create
  - [ ] t344. vm start
  - [ ] t345. vm stop
  - [ ] t346. vm restart
  - [ ] t347. vm delete
- [ ] t348. stratos-cli ip
  - [ ] t349. ip list
  - [ ] t350. ip allocate
  - [ ] t351. ip associate
  - [ ] t352. ip release
- [ ] t353. stratos-cli module
  - [ ] t354. module list
  - [ ] t355. module install
  - [ ] t356. module uninstall
  - [ ] t357. module configure
  - [ ] t358. module start
  - [ ] t359. module stop
  - [ ] t360. module restart
  - [ ] t361. module reload
  - [ ] t362. module health
  - [ ] t363. module backup
  - [ ] t364. module restore
- [ ] t365. stratos-cli health
  - [ ] t366. health check

---

## Phase 10: Monitoring & Logging

### 10.1 Logging System
- [ ] t367. Implement centralized logging
- [ ] t368. Create log aggregation
- [ ] t369. Implement log rotation
- [ ] t370. Create log viewer UI
- [ ] t371. Implement log search

### 10.2 Monitoring
- [ ] t372. Implement HealthChecker
  - [ ] t373. Component health checks
  - [ ] t374. Service health checks
  - [ ] t375. Module health checks
- [ ] t376. Implement MetricsCollector
  - [ ] t377. System metrics (CPU, memory, disk)
  - [ ] t378. Service metrics
  - [ ] t379. Module metrics
- [ ] t380. Implement AlertManager
  - [ ] t381. Alert rules
  - [ ] t382. Alert channels (email, webhook, SMS)
  - [ ] t383. Alert escalation
  - [ ] t384. Alert history

### 10.3 Dashboards
- [ ] t385. Create system dashboard
- [ ] t386. Create module dashboards
- [ ] t387. Create real-time charts
- [ ] t388. Create historical reports

---

## Phase 11: Backup & Recovery

### 11.1 Backup System
- [ ] t389. Implement BackupManager
  - [ ] t390. Database backup
  - [ ] t391. Configuration backup
  - [ ] t392. Certificate backup
  - [ ] t393. Module data backup
- [ ] t394. Implement Backup Scheduling
  - [ ] t395. Cron-like scheduler
  - [ ] t396. Backup retention policies
  - [ ] t397. Incremental backups
- [ ] t398. Implement Remote Backup
  - [ ] t399. S3 compatibility
  - [ ] t400. SCP/SFTP
  - [ ] t401. Rsync

### 11.2 Recovery
- [ ] t402. Implement RestoreManager
  - [ ] t403. Full restore
  - [ ] t404. Selective restore
  - [ ] t405. Point-in-time restore
- [ ] t406. Implement Disaster Recovery
  - [ ] t407. Failover procedures
  - [ ] t408. Recovery testing
  - [ ] t409. Recovery documentation

---

## Phase 12: Documentation & Deployment

### 12.1 Documentation
- [x] t410. Technical specification
- [x] t411. Module specification
- [x] t412. Testing specification
- [x] t413. Migration guide
- [ ] t414. API documentation (OpenAPI/Swagger)
- [ ] t415. User manual
- [ ] t416. Administrator guide
- [ ] t417. Developer guide
- [ ] t418. Module development guide

### 12.2 Deployment
- [ ] t419. Create installation script
- [ ] t420. Create system service files (systemd)
- [ ] t421. Create Docker deployment
- [ ] t422. Create Kubernetes manifests
- [ ] t423. Create Ansible playbook
- [ ] t424. Create Terraform configurations

### 12.3 Release
- [ ] t425. Create release process
- [ ] t426. Create changelog
- [ ] t427. Create release notes template
- [ ] t428. Set up release automation
- [ ] t429. Create package (deb, rpm)

---

## Phase 13: Testing & QA

### 13.1 Unit Testing
- [ ] t430. Write unit tests for core components
- [ ] t431. Achieve >80% code coverage
- [ ] t432. Set up continuous testing

### 13.2 Integration Testing
- [ ] t433. Write integration tests
- [ ] t434. Test component interactions
- [ ] t435. Test API endpoints

### 13.3 End-to-End Testing
- [ ] t436. Write E2E tests
- [ ] t437. Test complete workflows
- [ ] t438. Test migration scenarios

### 13.4 Performance Testing
- [ ] t439. Load testing
- [ ] t440. Stress testing
- [ ] t441. Scalability testing

### 13.5 Security Testing
- [ ] t442. Penetration testing
- [ ] t443. Vulnerability scanning
- [ ] t444. Security audit

---

## Current Sprint: Phase 1-2 (Foundation & Core)

### Immediate Tasks (Week 1-2)

#### Priority 1: Project Setup
1. [ ] t445. Create directory structure
2. [ ] t446. Set up meson build system
3. [ ] t447. Create dependency management
4. [ ] t448. Set up development environment

#### Priority 2: Core Infrastructure
1. [ ] t449. Implement Configuration class
2. [ ] t450. Implement Logger class
3. [ ] t451. Implement Database class
4. [ ] t452. Create main application entry point

#### Priority 3: Build & Test
1. [ ] t453. Create first successful build
2. [ ] t454. Create basic unit tests
3. [ ] t455. Set up CI/CD pipeline

---

## Development Guidelines

### Code Style
- Follow C++17 standard
- Use clang-format for formatting
- Write self-documenting code
- Add comments for complex logic
- Follow RAII principles

### Testing
- Write tests for all new features
- Maintain >80% code coverage
- Use pytest for Python tests
- Use Catch2 for C++ tests

### Documentation
- Update docs with code changes
- Document all public APIs
- Include usage examples
- Keep README up to date

### Version Control
- Use feature branches
- Write meaningful commit messages
- Create pull requests for review
- Squash commits before merging

---

## Progress Tracking

### Completed
- ✅ Documentation (4 comprehensive specs)
- ✅ Phase 1: Project Foundation (build system, directory structure)
- ✅ Phase 2: Core Engine (Configuration, Logger, Database, EventManager, etc.)
- ✅ Phase 5.1: Cloud Provider Abstraction (AWS, GCP, Aliyun providers)
- ✅ Phase 5.2-5.3: VM Orchestration and Operations (VMManager, Snapshots, Backups, Migration)
- ✅ Phase 6: IP Address Management (IPManager, IPPools, Tracking, Cloud Integration)
- ✅ Phase 7.1-7.2: Module System (ModuleManager, Registry, ScriptRunner)
- ✅ Phase 7.4: Built-in Modules (nginx, apache, postgresql - structure and scripts)

### In Progress
- 🔄 Phase 3: Web Interface (CivetWeb integration complete, handlers need implementation)
- 🔄 Phase 4: Domain Management (not started)
- 🔄 Phase 8-13: Testing infrastructure, CLI enhancements, Monitoring, Documentation

### Build Status
- ✅ stratos-cli (449K) - Working
- ✅ stratos-core (4.1M) - Working
- ✅ test-core - Built
- ✅ test-api - Built
- ❌ stratos-gui - wxWidgets ribbon missing (environment issue)

### Up Next
- ⏳ Phase 3: Complete REST API handlers
- ⏳ Phase 4: Domain Management implementation
- ⏳ Phase 8: Module testing infrastructure (Docker sandbox)
- ⏳ Production deployments and packaging
- ⏳ REST API implementation (fix existing stubs)

---

## Notes

- Target release: Q2 2026
- Priority: Stability over features
- Focus on module system as key differentiator
- Ensure backward compatibility
- Security-first approach

---

## Resources

- [CivetWeb Documentation](https://civetweb.github.io/civetweb/)
- [SQLite Documentation](https://www.sqlite.org/docs.html)
- [ACME Protocol RFC 8555](https://tools.ietf.org/html/rfc8555)
- [AWS SDK for C++](https://aws.amazon.com/sdk-for-cpp/)
- [Namecheap API Docs](https://www.namecheap.com/support/api/intro/)
- [GoDaddy API Docs](https://developer.godaddy.com/)
