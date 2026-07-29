# Huayan Deploy

> Status: code-adjacent asset index  
> Canonical operations baseline: `docs/zh-CN/09-部署运维/`  
> Canonical architecture boundary: `docs/zh-CN/04-系统架构/部署视图.md`

## Purpose

This directory holds deployment-related scripts, configuration templates, package inputs, and experimental assets. Directory or file presence does not prove a deployment mode is supported, verified, or deliverable.

## Asset status

- `compose/`, `k3s/`, `k8s/`, and `package/` are local assets with independent maturity.
- A concrete release may use only assets explicitly named and validated by its version deployment baseline.
- No topology in this directory is the cross-version default.
- Production credentials, customer addresses, secrets, engineering instances, and proprietary topology must not be committed here.

## Use

Before using an asset, verify its owner, target version, supported environment, dependencies, configuration inputs, security boundary, health criteria, upgrade/rollback path, and L6 evidence. Missing evidence means the asset is not deliverable.

## References

- [Deployment operations overview](../docs/zh-CN/09-部署运维/部署运维总览.md)
- [Installation and offline deployment](../docs/zh-CN/09-部署运维/安装与离线部署指南.md)
- [Deployment architecture view](../docs/zh-CN/04-系统架构/部署视图.md)
- GitHub Issue #1028
