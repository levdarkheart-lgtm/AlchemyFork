// Frozen a27b5ea842 captureMetalShadowScene append + small-family body.
        const auto append_prepared = [&](ALMetalWorldSpotShadowBatch& batch)
        {
            source_scope.entering(SourceDiagnostics::FailureStage::output_admission, type);
            if (batch.coverage == ALMetalWorldSpotShadowCoverage::opaque &&
                !batch.skin_palette)
            {
                ALMetalOpaqueShadowSource source;
                source.vertices = batch.vertices; source.indices = batch.indices;
                source.position_offset = batch.position_offset;
                source.vertex_count = batch.vertex_count;
                source.index_offset = batch.index_offset; source.index_count = batch.index_count;
                source.index_type = batch.index_type;
                source.modelview_projection = batch.modelview_projection;
                source.double_sided = batch.double_sided; source.reverse_z = owner.reverse_z;
                const auto previous_size = owner.spot_shadow_batches.size();
                if (!owner.spot_shadow_admission.appendOpaque(owner.spot_shadow_batches, source))
                { fail(); return false; }
                if (owner.spot_shadow_batches.size() != previous_size)
                {
                    auto& appended = owner.spot_shadow_batches.back();
                    if (const auto* record = batch.sourceRecord())
                    {
                        appended.borrowPreparedInputs(record, nullptr, nullptr);
                        if (!record->matchesStableInputs(appended))
                            appended.clearBorrowedInputs();
                    }
                }
                else
                {
                    // Joined index ranges are a new tuple. Their individual
                    // source certificates do not cover the combined draw.
                    owner.spot_shadow_batches.back().clearBorrowedInputs();
                }
            }
            else
            {
                if (!owner.spot_shadow_admission.admitSeparate()) { fail(); return false; }
                owner.spot_shadow_batches.push_back(std::move(batch));
            }
            return true;
        };

                // Small families consume the immutable producer tuple directly.
                // Public native batches retain ordinary validation: comparing a
                // copied tuple to its certificate cost more than those checks.
                ALMetalWorldSpotShadowBatch batch;
                const auto& prototype = source->prototype();
                static_cast<ALMetalWorldSpotShadowValues&>(batch) = prototype;
                batch.borrowPreparedInputs(nullptr, palette, prototype.coverageDataIdentity());
                LLMatrix4a matrix;
                source_scope.entering(SourceDiagnostics::FailureStage::matrices, type);
                if (!getMetalSpotShadowModelviewProjection(info.mModelMatrix, matrix))
                { fail(); return; }
                std::memcpy(batch.modelview_projection, matrix.getF32ptr(), sizeof(batch.modelview_projection));
                if (texture_matrix && info.mTextureMatrix &&
                    owner.spot_shadow_coverage != ALMetalWorldSpotShadowCoverage::opaque &&
                    source->prototype().texture_count <= 1)
                    std::memcpy(batch.texture_matrix, info.mTextureMatrix->mMatrix, sizeof(batch.texture_matrix));
                if (palette)
                {
                    batch.skin_palette = palette->data();
                    batch.skin_palette_float_count = palette->size();
                    batch.skin_joint_count = palette->jointCount();
                }
                if (!append_prepared(batch)) return;
            
